// Surface evaluation shared by the forward meshlet pixel shader and the deferred shading pass: both
// describe one surface from one material, so the material keeps a single implementation.
//
// The includer declares the bindings this reads: FrameData, the material buffer, the bindless texture
// table, the four material samplers, the SSAO history and the previous frame's HZB.

struct SurfaceInputs
{
  float2 uv;
  float2 uv1;
  float3 normalW;
  float3 tangentW;
  float  tangentSign;
  float3 posW;
  uint   materialIndex;
  float  instanceScale;
  bool   isFrontFace;
};

struct SurfaceData
{
  GpuMaterialData material;
  PbrMaterial     pbr;
  float3          shadingNormal;
  float3          coatNormal;
  float3          emissive;
  float3          viewDir;
  float           thickness;
  float           alpha;
  float           ao;
  bool            unlit;
  float4          unlitColor;
};

// The material texture lookup lives here because the ray tracing passes need the same one.
#include "MaterialSampling.hlsli"

// Previous frame's SSAO (one frame lag, like the HZB), sampled with motion reprojection:
// without it thin close geometry swims a full halo width per frame. The history tap is bilinear,
// so at a silhouette it straddles the previous frame's foreground and background and bleeds the
// background's ao = 1 onto the edge (a white fringe). Validate against last frame's HZB (level 0
// is full-res reversed depth, larger = closer) and fall back to unoccluded on a depth mismatch.
float resolveSsaoFactor(float3 positionW)
{
  if (g_frameData.ssaoEnabled == 0)
    return 1.0f;

  // Where the ray traced occlusion is live it stands in for the screen space estimate rather than adding
  // to it: two occlusion terms multiplying the same ambient darken it twice for one occluder.
  if (g_frameData.rtAOEnabled != 0)
    return 1.0f;

  float4 prevClip = mul(float4(positionW, 1.0f), g_frameData.prevRenderViewProj);
  if (prevClip.w <= 0.0f)
    return 1.0f;

  float2 prevNdc = prevClip.xy / prevClip.w;
  float2 prevUv  = float2(prevNdc.x * 0.5f + 0.5f, 0.5f - prevNdc.y * 0.5f);
  if (any(prevUv < 0.0f) || any(prevUv > 1.0f))
    return 1.0f;

  const float2 hzbSize  = g_frameData.hzbResolution;
  const uint2 hzbTexel  = min(uint2(prevUv * hzbSize), uint2(hzbSize) - uint2(1, 1));
  const float prevDepth = 1.0f - g_hzbPrev[hzbTexel.y * uint(hzbSize.x) + hzbTexel.x];

  float4 curClip       = mul(float4(positionW, 1.0f), g_frameData.renderCamera.viewProj);
  const float curDepth = curClip.z / max(curClip.w, 1e-6f);

  // Metric comparison in view space: the NDC encoding compresses distance, so a fixed NDC
  // epsilon would be hair-trigger far away and blind up close. 5 cm + 5 % absorbs
  // reprojection jitter on the same surface; a foreground/background mix at a silhouette
  // misses by meters.
  const float prevViewDepth = viewDepthFromGBuffer(prevDepth, CAMERA_Z_NEAR, CAMERA_Z_FAR);
  const float curViewDepth  = viewDepthFromGBuffer(saturate(curDepth), CAMERA_Z_NEAR, CAMERA_Z_FAR);
  if (abs(prevViewDepth - curViewDepth) > max(0.05f, 0.05f * curViewDepth))
    return 1.0f;

  return g_ssaoHistory.Sample(g_linearClampSampler, prevUv);
}

SurfaceData loadSurface(SurfaceInputs input)
{
  SurfaceData surface;
  surface.material = g_materials[input.materialIndex];

  GpuMaterialData material = surface.material;

  // Double-sided lighting: backfaces shade with the flipped geometric normal so both
  // sides receive light; the TBN frame built below follows automatically.
  float3 shadingNormal = flipNormalForBackface(normalize(input.normalW), input.isFrontFace);

  float2 baseColorUv     = resolveMaterialUv(input.uv, input.uv1, material.baseColorTransform);
  float4 baseColorSample = sampleMaterialTexture(material.baseColorTextureIndex, baseColorUv, material.flags);

  if (material.flags & MATERIAL_FLAG_ALPHA_MASK)
    clip(materialAlphaMask(material.baseColorTextureIndex, baseColorUv, material.flags) - material.alphaCutoff);

  surface.alpha = computeMaterialAlpha(material, baseColorSample.a);

  // glTF: a material without an emissive texture emits white, so the factor and the strength act
  // on their own (the flag only tells whether there is a texture to sample).
  float3 emissiveTexel = 1.0f;
  if (material.flags & MATERIAL_FLAG_HAS_EMISSIVE)
  {
    float2 emissiveUv = resolveMaterialUv(input.uv, input.uv1, material.emissiveTransform);
    emissiveTexel     = sampleMaterialTexture(material.emissiveTextureIndex, emissiveUv, material.flags).rgb;
  }
  surface.emissive = computeEmissive(emissiveTexel, material.emissiveFactor.rgb, material.emissiveStrength);

  // KHR_materials_unlit: base color (+ emissive) with no lighting, AO, or normal mapping.
  if (material.flags & MATERIAL_FLAG_UNLIT)
  {
    surface.unlit         = true;
    surface.unlitColor    = composeUnlitColor(baseColorSample.rgb, material.baseColorFactor.rgb, surface.emissive, surface.alpha);
    surface.shadingNormal = shadingNormal;
    surface.coatNormal    = shadingNormal;
    return surface;
  }

  float2 mrUv     = resolveMaterialUv(input.uv, input.uv1, material.metallicRoughnessTransform);
  float4 mrSample = (material.flags & MATERIAL_FLAG_HAS_METALLIC_ROUGHNESS)
                        ? sampleMaterialTexture(material.metallicRoughnessTextureIndex, mrUv, material.flags)
                        : float4(0.0f, 0.0f, 0.0f, 0.0f);

  // KHR_materials_specular: the strength texture carries its value in the alpha channel, the
  // optional F0 color texture in rgb. Untextured slots leave the factors as they are.
  float specularStrength = 1.0f;
  if (material.flags & MATERIAL_FLAG_HAS_SPECULAR)
  {
    float2 specularUv = resolveMaterialUv(input.uv, input.uv1, material.specularTransform);
    specularStrength  = sampleMaterialTexture(material.specularTextureIndex, specularUv, material.flags).a;
  }

  float3 specularColor = 1.0f;
  if (material.flags & MATERIAL_FLAG_HAS_SPECULAR_COLOR)
  {
    float2 specularColorUv = resolveMaterialUv(input.uv, input.uv1, material.specularColorTransform);
    specularColor          = sampleMaterialTexture(material.specularColorTextureIndex, specularColorUv, material.flags).rgb;
  }

  // KHR_materials_transmission (red channel) and KHR_materials_volume (green channel): the factors
  // scale the sampled values, a material without the maps keeps its factor alone.
  float transmission = material.transmissionFactor;
  if (material.flags & MATERIAL_FLAG_HAS_TRANSMISSION)
  {
    float2 transmissionUv = resolveMaterialUv(input.uv, input.uv1, material.transmissionTransform);
    transmission          = saturate(transmission * sampleMaterialTexture(material.transmissionTextureIndex, transmissionUv, material.flags).r);
  }

  float thickness = material.thicknessFactor;
  if (material.flags & MATERIAL_FLAG_HAS_THICKNESS)
  {
    float2 thicknessUv = resolveMaterialUv(input.uv, input.uv1, material.thicknessTransform);
    thickness          = thickness * sampleMaterialTexture(material.thicknessTextureIndex, thicknessUv, material.flags).g;
  }
  surface.thickness = thickness;

  // KHR_materials_clearcoat: интенсивность коата (красный канал) и его шероховатость (зелёный) приходят
  // двумя картами, у коата может быть своя карта нормалей. Нормаль коата строится от геометрической
  // нормали независимо от карты базы, поэтому считается здесь — до наложения карты базы.
  float clearcoat          = material.clearcoatFactor;
  float clearcoatRoughness = material.clearcoatRoughnessFactor;
  float3 coatNormal        = shadingNormal;
  if (material.flags & MATERIAL_FLAG_HAS_CLEARCOAT)
  {
    float2 clearcoatUv = resolveMaterialUv(input.uv, input.uv1, material.clearcoatTransform);
    clearcoat = saturate(clearcoat * sampleMaterialTexture(material.clearcoatTextureIndex, clearcoatUv, material.flags).r);
  }
  if (material.flags & MATERIAL_FLAG_HAS_CLEARCOAT_ROUGHNESS)
  {
    float2 clearcoatRoughnessUv = resolveMaterialUv(input.uv, input.uv1, material.clearcoatRoughnessTransform);
    clearcoatRoughness = saturate(
        clearcoatRoughness * sampleMaterialTexture(material.clearcoatRoughnessTextureIndex, clearcoatRoughnessUv, material.flags).g);
  }
  if (material.flags & MATERIAL_FLAG_HAS_CLEARCOAT_NORMAL)
  {
    float2 clearcoatNormalUv = resolveMaterialUv(input.uv, input.uv1, material.clearcoatNormalTransform);
    float3 clearcoatTexel    = sampleMaterialTexture(material.clearcoatNormalTextureIndex, clearcoatNormalUv, material.flags).xyz;
    coatNormal               = applyNormalMap(coatNormal, input.tangentW, input.tangentSign, clearcoatTexel, material.clearcoatNormalScale);
  }
  surface.coatNormal = coatNormal;

  // KHR_materials_sheen: цвет ворса (sRGB, rgb своей карты) и шероховатость (альфа своей карты).
  // Нулевой sheenColorFactor выключает слой целиком — это правило спеки, поэтому карты не обязательны.
  float3 sheenColor     = material.sheenFactors.rgb;
  float  sheenRoughness = material.sheenFactors.a;
  if (material.flags & MATERIAL_FLAG_HAS_SHEEN_COLOR)
  {
    float2 sheenColorUv = resolveMaterialUv(input.uv, input.uv1, material.sheenColorTransform);
    sheenColor          = sheenColor * sampleMaterialTexture(material.sheenColorTextureIndex, sheenColorUv, material.flags).rgb;
  }
  if (material.flags & MATERIAL_FLAG_HAS_SHEEN_ROUGHNESS)
  {
    float2 sheenRoughnessUv = resolveMaterialUv(input.uv, input.uv1, material.sheenRoughnessTransform);
    sheenRoughness          = sheenRoughness * sampleMaterialTexture(material.sheenRoughnessTextureIndex, sheenRoughnessUv, material.flags).a;
  }

  // KHR_materials_anisotropy: ось растяжения блика и его сила. Направление по умолчанию — касательная,
  // карта задаёт своё в rg ([-1,1]), поворот из фактора применяется поверх обоих, синий канал карты
  // масштабирует силу (раздел Implementation Notes спеки).
  float  anisotropyStrength  = material.anisotropyParams.x;
  float2 anisotropyDirection = float2(1.0f, 0.0f);
  if (material.flags & MATERIAL_FLAG_HAS_ANISOTROPY)
  {
    float2 anisotropyUv    = resolveMaterialUv(input.uv, input.uv1, material.anisotropyTransform);
    float3 anisotropyTexel = sampleMaterialTexture(material.anisotropyTextureIndex, anisotropyUv, material.flags).rgb;
    anisotropyDirection    = normalize(anisotropyTexel.rg * 2.0f - 1.0f);
    anisotropyStrength     = anisotropyStrength * anisotropyTexel.b;
  }
  const float2 anisotropyRotation = float2(cos(material.anisotropyParams.y), sin(material.anisotropyParams.y));
  anisotropyDirection = float2(anisotropyRotation.x * anisotropyDirection.x - anisotropyRotation.y * anisotropyDirection.y,
                               anisotropyRotation.y * anisotropyDirection.x + anisotropyRotation.x * anisotropyDirection.y);

  const float3 anisotropyBaseTangent   = normalize(input.tangentW);
  const float3 anisotropyBaseBitangent = normalize(cross(shadingNormal, anisotropyBaseTangent)) * input.tangentSign;
  const float3 anisotropyTangent       = normalize(anisotropyBaseTangent * anisotropyDirection.x + anisotropyBaseBitangent * anisotropyDirection.y);
  const float3 anisotropyBitangent     = normalize(cross(shadingNormal, anisotropyTangent));

  const PbrMaterial basePbrMaterial = resolvePbrMaterial(
      material, baseColorSample.rgb * material.baseColorFactor.rgb, mrSample, specularStrength, specularColor, transmission,
      clearcoat, clearcoatRoughness, sheenColor, sheenRoughness, anisotropyStrength, anisotropyTangent, anisotropyBitangent);

  if (material.flags & MATERIAL_FLAG_HAS_NORMAL)
  {
    float2 normalUv    = resolveMaterialUv(input.uv, input.uv1, material.normalTransform);
    float3 normalTexel = sampleMaterialTexture(material.normalTextureIndex, normalUv, material.flags).xyz;
    shadingNormal      = applyNormalMap(shadingNormal, input.tangentW, input.tangentSign, normalTexel, material.normalScale);
  }
  surface.shadingNormal = shadingNormal;

  // Toksvig specular AA: widen the NDF lobes by the pixel-footprint normal variance, otherwise a
  // curved silhouette aliases into a hard 1px fresnel rim. Each lobe filters against the normal it
  // actually shades with; on flat surfaces the variance is zero and this is the identity.
  surface.pbr                       = basePbrMaterial;
  surface.pbr.linearRoughness       = filterRoughnessToksvig(basePbrMaterial.linearRoughness, shadingNormal);
  surface.pbr.clearcoatRoughness    = filterRoughnessToksvig(basePbrMaterial.clearcoatRoughness, coatNormal);
  surface.pbr.sheenRoughness        = filterRoughnessToksvig(basePbrMaterial.sheenRoughness, shadingNormal);

  surface.viewDir = computeViewDirection(g_frameData.renderCameraPosition.xyz, input.posW);

  float ao = 1.0f;
  if (material.flags & MATERIAL_FLAG_HAS_OCCLUSION)
  {
    float2 occlusionUv   = resolveMaterialUv(input.uv, input.uv1, material.occlusionTransform);
    float occlusionTexel = sampleMaterialTexture(material.occlusionTextureIndex, occlusionUv, material.flags).r;
    ao                   = computeOcclusion(occlusionTexel, material.occlusionStrength);
  }
  surface.ao = applySsao(ao, resolveSsaoFactor(input.posW));
  surface.unlit = false;
  return surface;
}

// The ray traced sun shadow of this frame: the RtShadow pass traced one ray per pixel and left its
// factor in screen space, so the lookup projects the shaded point back to the pixel it came from.
float sampleRayTracedSunShadow(float3 positionW)
{
  const float4 clip = mul(float4(positionW, 1.0f), g_frameData.renderCamera.viewProj);
  if (clip.w <= 0.0f)
    return 1.0f;

  const float2 screenUv = float2(clip.x / clip.w * 0.5f + 0.5f, 0.5f - clip.y / clip.w * 0.5f);
  // The traced factor is one ray per pixel and comes with a hard edge; the linear tap averages the
  // 2x2 neighbourhood into it, which is what keeps the boundary from crawling with the camera. The
  // real filtering (a denoiser over several surfaces) is the denoise stage's job.
  return g_rtShadow.SampleLevel(g_linearClampSampler, saturate(screenUv), 0.0f);
}

// The direct light the resampling pass of this frame produced: the pass wrote one texel per render
// pixel, and the shaded point IS the pixel it came from, so the lookup projects the point back to its
// pixel exactly as the traced shadow lookup does.
float3 sampleResampledDirectLight(float3 positionW)
{
  const float4 clip = mul(float4(positionW, 1.0f), g_frameData.renderCamera.viewProj);
  if (clip.w <= 0.0f)
    return 0.0f;

  const float2 screenUv = float2(clip.x / clip.w * 0.5f + 0.5f, 0.5f - clip.y / clip.w * 0.5f);
  return g_rtDiLighting.SampleLevel(g_linearClampSampler, saturate(screenUv), 0.0f).rgb;
}

// Shading of one surface: the environment, the transmitted part of a transmissive material, the sun
// with its cascades and the local lights, and the cloud layer's share of the sun. The forward pixel
// shader and the deferred shading pass both call this over the same SurfaceData - one implementation
// over one set of inputs is what keeps the two paths equal.
//
// screenSpaceLighting tells the two callers apart: the deferred pass shades the surfaces its own
// G-buffer pixels describe, so it reads the traced shadow and the resampled direct light by projecting
// the surface into the frame. The forward pass shades geometry on top of those pixels - window glass,
// awnings, decals - whose screen position holds a different surface's light, so it computes its own
// from the cascades and the local lights.
//
// tracedDiffuseAmbient is the other input that differs by caller: what the traced indirect light adds
// to the environment cube's diffuse irradiance, handed to the shared ambient term (see
// calcEnvironmentIbl). The deferred pass samples the probe volume and passes the difference between it
// and the cube; the forward pass traces nothing and leaves it at zero.
float4 shadeSurface(SurfaceData surface, float3 positionW, float instanceScale, bool screenSpaceLighting = true,
                    float3 tracedDiffuseAmbient = float3(0.0f, 0.0f, 0.0f))
{
  float3 ambient =
      calcEnvironmentIbl(surface.pbr, surface.shadingNormal, surface.coatNormal, surface.viewDir, surface.ao, g_environmentRadiance, g_environmentIrradiance, g_linearClampSampler,
                         tracedDiffuseAmbient);

  // The environment cubes are baked from the day sky whatever the render mode is: at night the
  // image-based ambient would outshine the lamps, so it is scaled down to a night level here. The
  // direct lights and the emissive stay untouched.
  if (g_frameData.renderMode == RENDER_MODE_NIGHT)
    ambient *= NIGHT_ENVIRONMENT_INTENSITY;

  // KHR_materials_transmission: the surface answers part of the light with what it transmits instead of
  // a diffuse reflection (the diffuse part is already scaled down by the same amount in
  // resolvePbrMaterial). The transmitted light comes from the frame copy, read where the refracted ray
  // leaves the volume; outside the screen the environment cubemap stands in for it.
  if (surface.pbr.transmission > 0.0f)
  {
    const float  worldThickness = surface.thickness * instanceScale;
    const float3 direction      = transmittedDirection(surface.shadingNormal, surface.viewDir, surface.material.ior, worldThickness > 0.0f);
    const float4 exitClip       = mul(float4(positionW + direction * worldThickness, 1.0f), g_frameData.renderCamera.viewProj);

    float2 backgroundUv     = float2(0.0f, 0.0f);
    float  backgroundWeight = 0.0f;
    if (exitClip.w > 0.0f)
    {
      backgroundUv     = float2(exitClip.x / exitClip.w * 0.5f + 0.5f, 0.5f - exitClip.y / exitClip.w * 0.5f);
      backgroundWeight = (all(backgroundUv >= 0.0f) && all(backgroundUv <= 1.0f)) ? 1.0f : 0.0f;
    }

    // Microfacets refract in different directions, so roughness blurs the transmitted image: the
    // roughness picks a level of the copy's mip chain, as the reference viewer blurs the background it
    // refracts.
    const float  backgroundMip = surface.pbr.linearRoughness * (TRANSMISSION_BACKGROUND_MIPS - 1);
    const float3 background    = g_sceneColorCopy.SampleLevel(g_linearClampSampler, saturate(backgroundUv), backgroundMip).rgb;

    ambient += calcTransmittedEnvironment(
        surface.pbr, surface.material, surface.shadingNormal, surface.viewDir, worldThickness, background, backgroundWeight,
        g_environmentRadiance, g_linearClampSampler);
  }

  float viewZ = mul(float4(positionW, 1.0f), g_frameData.renderCamera.view).z;
  // The ray traced path replaces the cascade lookup with the traced factor, but only up close: the
  // traced shadow is a ray per pixel and a hard, undenoised edge, and its bias stops being enough at
  // range - the band below moves the shadow a pixel takes from the traced factor to the cascade's, so
  // a distant facade is shadowed by the same cascades the raster paths use and not by a stray ray.
  // Both are the same sun's visibility, so only the estimate changes across the band, not the light.
  const float rasterSunShadow = calcSunShadowFactor(positionW, surface.shadingNormal, viewZ, g_frameData.sunCascades,
                                                    g_frameData.sunCascadeCount, g_sunShadowMap, g_shadowSampler);
  const float tracedShare = (g_frameData.rtShadowsEnabled != 0 && screenSpaceLighting)
                                ? saturate((RT_SUN_SHADOW_BLEND_FAR - abs(viewZ)) /
                                           max(RT_SUN_SHADOW_BLEND_FAR - RT_SUN_SHADOW_BLEND_NEAR, 1.0f))
                                : 0.0f;
  float sunShadowFactor = lerp(rasterSunShadow, sampleRayTracedSunShadow(positionW), tracedShare);
  // The clouds take their share of the same sun: the map holds what the light has left after the
  // layer on its way down to this spot of the ground (see the cloud shadow pass).
  sunShadowFactor *= cloudLayerShadow(positionW,
                                      g_cloudShadowMap,
                                      g_linearClampSampler,
                                      float2(g_frameData.cloudShadowCenterX, g_frameData.cloudShadowCenterZ),
                                      g_frameData.cloudShadowExtent,
                                      g_frameData.cloudShadowsEnabled != 0);
  // The resampled direct light replaces the whole direct term while it is on: the sun, its shadow and
  // the local lights are what the resampling pass already accounted for. What it does not carry is the
  // sun's *specular* - a reservoir samples the light's radiance over the surface's plane, and a
  // mirror-like lobe has no area there - so the sun's specular half is added back on the same shadow
  // factor (the traced one in the ray traced path) and the same cloud share the raster branch would
  // have multiplied it by. Without it every glossy surface in the ray traced path lost its highlight.
  float3 direct = (g_frameData.rtDiEnabled != 0 && screenSpaceLighting)
                      ? sampleResampledDirectLight(positionW) +
                            calcSunSpecular(surface.pbr, surface.shadingNormal, surface.coatNormal, surface.viewDir, g_frameData.sun, sunShadowFactor)
                      : calcDirectLighting(
                            surface.pbr, surface.shadingNormal, surface.coatNormal, surface.viewDir, positionW, g_frameData.sun, g_frameData.lights,
                            g_frameData.lightCount, g_frameData.renderMode, sunShadowFactor, g_frameData.localShadowCasters,
                            g_frameData.localShadowCasterCount, g_localShadowAtlas, g_shadowSampler);

  return composeShadedColor(direct, ambient, surface.emissive, surface.alpha);
}

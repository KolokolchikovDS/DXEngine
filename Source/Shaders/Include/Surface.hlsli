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

float4 sampleMaterialTexture(uint textureIndex, float2 uv, uint materialFlags)
{
  Texture2D tex = g_textures[textureIndex];
  if (materialFlags & MATERIAL_FLAG_SAMPLER_POINT)
  {
    if (materialFlags & MATERIAL_FLAG_SAMPLER_CLAMP)
      return tex.Sample(g_pointClampSampler, uv);
    return tex.Sample(g_pointWrapSampler, uv);
  }
  if (materialFlags & MATERIAL_FLAG_SAMPLER_CLAMP)
    return tex.Sample(g_linearClampSampler, uv);
  return tex.Sample(g_linearSampler, uv);
}

// Previous frame's SSAO (one frame lag, like the HZB), sampled with motion reprojection:
// without it thin close geometry swims a full halo width per frame. The history tap is bilinear,
// so at a silhouette it straddles the previous frame's foreground and background and bleeds the
// background's ao = 1 onto the edge (a white fringe). Validate against last frame's HZB (level 0
// is full-res reversed depth, larger = closer) and fall back to unoccluded on a depth mismatch.
float resolveSsaoFactor(float3 positionW)
{
  if (g_frameData.ssaoEnabled == 0)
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
    clip(baseColorSample.a - material.alphaCutoff);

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

// RAB_Surface.hlsli — the surface the resampling functions describe, decoded from the engine's
// G-buffer.
//
// The SDK asks the bridge for the fields it weighs its light samples with: the world position, the
// shading and geometric normals, the linear view depth, the view direction and the material. The
// engine answers from the buffers the geometry pass wrote, with the material evaluation the deferred
// shading pass runs — the same Pbr.hlsli helpers over the same G-buffer channels. That decode cannot
// be the loadSurface() of Include/Surface.hlsli itself: that function also reads the SSAO history, the
// HZB, the shadow atlases and the environment cubes, and this pass has none of those bindings.

#ifndef RAB_SURFACE_HLSLI
#define RAB_SURFACE_HLSLI

#include "RAB_Buffers.hlsli"
#include "RAB_Material.hlsli"

#include "Rtxdi/Utils/RandomSamplerState.hlsli"

#include "Include/Utils.hlsli"

// The material evaluation wants the meshlet math library the same way the forward pixel shader brings
// it in, and the camera helpers come with the atmosphere header (this pass needs neither the sky nor
// the multiple scattering input).
#define ML_NAMESPACE
#include "Include/ml.hlsli"

#include "Include/Octahedral.hlsli"
#include "Include/Pbr.hlsli"

#define ATMOSPHERE_NO_MULTIPLE_SCATTERING
#include <Include/Atmosphere.hlsli>

// A surface with enough information to evaluate a BRDF
struct RAB_Surface
{
  float3 worldPos;
  float3 viewDir;
  float3 normal;
  float3 geoNormal;
  float viewDepth;
  float diffuseProbability;
  RAB_Material material;
};

RAB_Surface RAB_EmptySurface()
{
  RAB_Surface surface = (RAB_Surface)0;
  surface.viewDepth = BACKGROUND_DEPTH;
  return surface;
}

// Whether the surface carries a real surface or is the sky the background pass drew.
bool RAB_IsSurfaceValid(RAB_Surface surface)
{
  return surface.viewDepth != BACKGROUND_DEPTH;
}

float3 RAB_GetSurfaceWorldPos(RAB_Surface surface)
{
  return surface.worldPos;
}

// The world space normal the surface shades with, its normal map applied.
float3 RAB_GetSurfaceNormal(RAB_Surface surface)
{
  return surface.normal;
}

// The world space normal of the surface without the material's normal map.
float3 RAB_GetSurfaceGeoNormal(RAB_Surface surface)
{
  return surface.geoNormal;
}

// The vector from the surface towards the camera.
float3 RAB_GetSurfaceViewDir(RAB_Surface surface)
{
  return surface.viewDir;
}

// The linear view depth of the surface. The engine and the SDK have to agree on what "linear depth"
// means here: it is the view space depth the motion vectors carry in their .z as a difference of two
// of these (see RAB_GetScreenSpaceMotion).
float RAB_GetSurfaceLinearDepth(RAB_Surface surface)
{
  return surface.viewDepth;
}

RAB_Material RAB_GetMaterial(RAB_Surface surface)
{
  return surface.material;
}

float RAB_GetSurfaceRoughness(RAB_Surface surface)
{
  return surface.material.roughness;
}

// The probability the BRDF sampling picks the diffuse lobe over the specular one: the luminance each
// lobe would carry at this surface, which is what keeps a glossy surface sampling its highlight.
float RAB_GetSurfaceDiffuseProbability(RAB_Surface surface)
{
  const float diffuseWeight = RTXDI_Luminance(surface.material.diffuseAlbedo);
  const float specularWeight = RTXDI_Luminance(ml::BRDF::FresnelTerm_Schlick(surface.material.specularF0, dot(surface.viewDir, surface.normal)));
  const float totalWeight = diffuseWeight + specularWeight;
  return totalWeight < 1e-7f ? 1.0f : diffuseWeight / totalWeight;
}

// ---- World position ----

// The inverse of a 4x4 matrix, by its adjugate: every entry is a cofactor over the determinant. HLSL
// has no inverse() intrinsic, and the bridge needs one because the previous frame's camera is only
// reachable through the inverse of the view-projection it left behind. The cofactors come out
// transposed (the adjugate is the transpose of the cofactor matrix), so the result is transposed back.
float4x4 rabInverseMatrix(float4x4 matrix)
{
  const float minor00 = matrix[2][2] * matrix[3][3] - matrix[3][2] * matrix[2][3];
  const float minor01 = matrix[2][1] * matrix[3][3] - matrix[3][1] * matrix[2][3];
  const float minor02 = matrix[2][1] * matrix[3][2] - matrix[3][1] * matrix[2][2];
  const float minor03 = matrix[2][0] * matrix[3][3] - matrix[3][0] * matrix[2][3];
  const float minor04 = matrix[2][0] * matrix[3][2] - matrix[3][0] * matrix[2][2];
  const float minor05 = matrix[2][0] * matrix[3][1] - matrix[3][0] * matrix[2][1];
  const float minor06 = matrix[1][2] * matrix[3][3] - matrix[3][2] * matrix[1][3];
  const float minor07 = matrix[1][1] * matrix[3][3] - matrix[3][1] * matrix[1][3];
  const float minor08 = matrix[1][1] * matrix[3][2] - matrix[3][1] * matrix[1][2];
  const float minor09 = matrix[1][0] * matrix[3][3] - matrix[3][0] * matrix[1][3];
  const float minor10 = matrix[1][0] * matrix[3][2] - matrix[3][0] * matrix[1][2];
  const float minor11 = matrix[1][0] * matrix[3][1] - matrix[3][0] * matrix[1][1];
  const float minor12 = matrix[1][2] * matrix[2][3] - matrix[2][2] * matrix[1][3];
  const float minor13 = matrix[1][1] * matrix[2][3] - matrix[2][1] * matrix[1][3];
  const float minor14 = matrix[1][1] * matrix[2][2] - matrix[2][1] * matrix[1][2];
  const float minor15 = matrix[1][0] * matrix[2][3] - matrix[2][0] * matrix[1][3];
  const float minor16 = matrix[1][0] * matrix[2][2] - matrix[2][0] * matrix[1][2];
  const float minor17 = matrix[1][0] * matrix[2][1] - matrix[2][0] * matrix[1][1];

  const float4x4 cofactors = float4x4(
      float4((matrix[1][1] * minor00 - matrix[1][2] * minor01 + matrix[1][3] * minor02),
             -(matrix[1][0] * minor00 - matrix[1][2] * minor03 + matrix[1][3] * minor04),
             (matrix[1][0] * minor01 - matrix[1][1] * minor03 + matrix[1][3] * minor05),
             -(matrix[1][0] * minor02 - matrix[1][1] * minor04 + matrix[1][2] * minor05)),
      float4(-(matrix[0][1] * minor00 - matrix[0][2] * minor01 + matrix[0][3] * minor02),
             (matrix[0][0] * minor00 - matrix[0][2] * minor03 + matrix[0][3] * minor04),
             -(matrix[0][0] * minor01 - matrix[0][1] * minor03 + matrix[0][3] * minor05),
             (matrix[0][0] * minor02 - matrix[0][1] * minor04 + matrix[0][2] * minor05)),
      float4((matrix[0][1] * minor06 - matrix[0][2] * minor07 + matrix[0][3] * minor08),
             -(matrix[0][0] * minor06 - matrix[0][2] * minor09 + matrix[0][3] * minor10),
             (matrix[0][0] * minor07 - matrix[0][1] * minor09 + matrix[0][3] * minor11),
             -(matrix[0][0] * minor08 - matrix[0][1] * minor10 + matrix[0][2] * minor11)),
      float4(-(matrix[0][1] * minor12 - matrix[0][2] * minor13 + matrix[0][3] * minor14),
             (matrix[0][0] * minor12 - matrix[0][2] * minor15 + matrix[0][3] * minor16),
             -(matrix[0][0] * minor13 - matrix[0][1] * minor15 + matrix[0][3] * minor17),
             (matrix[0][0] * minor14 - matrix[0][1] * minor16 + matrix[0][2] * minor17)));

  const float determinant = dot(matrix[0], cofactors[0]);
  return transpose(cofactors) / determinant;
}

// The previous frame's clip space to world space map: the frame keeps the previous view-projection and
// no second camera, so this inverse is the only way back into the previous frame's camera. One
// projection's worth of work per pixel, and not per shadow ray: the inverse is a uniform expression.
float4x4 rabPreviousClipToWorld()
{
  return rabInverseMatrix(g_frameData.prevRenderViewProj);
}

// The world position of a pixel of the current frame: its camera ray walked to the linear view depth,
// the reconstruction the deferred shading pass runs (the far plane position comes from the frame's
// frustum corners, and the ray reaches the view depth where it crosses the view axis).
float3 rabWorldPositionFromCameraRay(int2 pixelPosition, float viewDepth)
{
  const float2 screenUv = (float2(pixelPosition) + 0.5f) / g_frameData.resolution;
  const float3 cameraPosition = g_frameData.renderCameraPosition.xyz;
  const float3 rayDirection = normalize(farPlanePosition(g_frameData.renderCamera, screenUv) - cameraPosition);
  const float3 viewForward = normalize(farPlanePosition(g_frameData.renderCamera, float2(0.5f, 0.5f)) - cameraPosition);

  return cameraPosition + rayDirection * (viewDepth / max(dot(rayDirection, viewForward), 1e-3f));
}

// The world position of a pixel of the previous frame: the un-projection of the pixel's depth with the
// previous frame's view-projection, so it lands exactly on the surface that wrote the previous
// G-buffer, whatever the camera did in between.
float3 rabPreviousWorldPosition(int2 pixelPosition, float depth)
{
  const float2 screenUv = (float2(pixelPosition) + 0.5f) / g_frameData.resolution;
  const float2 ndc = float2(screenUv.x * 2.0f - 1.0f, 1.0f - screenUv.y * 2.0f);

  const float4 worldPosition = mul(float4(ndc, depth, 1.0f), rabPreviousClipToWorld());
  return worldPosition.xyz / max(worldPosition.w, 1e-6f);
}

// The previous frame's camera: a projection sends the camera to clip space (0, 0, z, 0) — every point
// of the clip space with no x, y and no w un-projects to the centre of the projection — so the third
// column of the inverse view-projection hands it back exactly.
float3 rabPreviousCameraPosition()
{
  const float4 cameraPosition = mul(float4(0.0f, 0.0f, 1.0f, 0.0f), rabPreviousClipToWorld());
  return cameraPosition.xyz / cameraPosition.w;
}

// ---- Material ----

// The material of a G-buffer entry, in the form the SDK's BRDF wants it. The decode is the deferred
// shading pass's chain up to the point where the two models part: glTF base colour, metallic
// roughness, KHR_materials_specular and transmission all act on the albedo and the F0 of the
// resampling weights, while clearcoat, sheen and anisotropy only add layers to the final shading, and
// none of them changes those three numbers.
RAB_Material rabDecodeMaterial(GpuMaterialData material, float2 uv, float2 uv1)
{
  RAB_Material decoded = RAB_EmptyMaterial();

  const float2 baseColorUv = resolveMaterialUv(uv, uv1, material.baseColorTransform);
  const float4 baseColorSample = sampleMaterialTexture(material.baseColorTextureIndex, baseColorUv, material.flags);

  const float2 metallicRoughnessUv = resolveMaterialUv(uv, uv1, material.metallicRoughnessTransform);
  const float4 metallicRoughnessSample = (material.flags & MATERIAL_FLAG_HAS_METALLIC_ROUGHNESS)
                                             ? sampleMaterialTexture(material.metallicRoughnessTextureIndex, metallicRoughnessUv, material.flags)
                                             : float4(0.0f, 0.0f, 0.0f, 0.0f);

  float specularStrength = 1.0f;
  if (material.flags & MATERIAL_FLAG_HAS_SPECULAR)
  {
    const float2 specularUv = resolveMaterialUv(uv, uv1, material.specularTransform);
    specularStrength = sampleMaterialTexture(material.specularTextureIndex, specularUv, material.flags).a;
  }

  float3 specularColor = 1.0f;
  if (material.flags & MATERIAL_FLAG_HAS_SPECULAR_COLOR)
  {
    const float2 specularColorUv = resolveMaterialUv(uv, uv1, material.specularColorTransform);
    specularColor = sampleMaterialTexture(material.specularColorTextureIndex, specularColorUv, material.flags).rgb;
  }

  float transmission = material.transmissionFactor;
  if (material.flags & MATERIAL_FLAG_HAS_TRANSMISSION)
  {
    const float2 transmissionUv = resolveMaterialUv(uv, uv1, material.transmissionTransform);
    transmission = saturate(transmission * sampleMaterialTexture(material.transmissionTextureIndex, transmissionUv, material.flags).r);
  }

  const PbrMaterial pbr = resolvePbrMaterial(material, baseColorSample.rgb * material.baseColorFactor.rgb, metallicRoughnessSample, specularStrength,
                                             specularColor, transmission,
                                             /*clearcoat*/ 0.0f, /*clearcoatRoughness*/ 0.0f, /*sheenColor*/ float3(0.0f, 0.0f, 0.0f),
                                             /*sheenRoughness*/ 0.0f, /*anisotropy*/ 0.0f, /*anisotropicTangent*/ float3(1.0f, 0.0f, 0.0f),
                                             /*anisotropicBitangent*/ float3(0.0f, 1.0f, 0.0f));

  decoded.diffuseAlbedo = pbr.albedo;
  decoded.specularF0 = pbr.rf0;
  decoded.roughness = max(pbr.linearRoughness, kMinRoughness);

  // glTF: a material without an emissive texture emits white, so the factor and the strength act on
  // their own. ReSTIR DI shades direct lighting only, so nothing reads this back yet - a surface that
  // glows is still a surface the light sampling may reuse a reservoir from.
  float3 emissiveTexel = 1.0f;
  if (material.flags & MATERIAL_FLAG_HAS_EMISSIVE)
  {
    const float2 emissiveUv = resolveMaterialUv(uv, uv1, material.emissiveTransform);
    emissiveTexel = sampleMaterialTexture(material.emissiveTextureIndex, emissiveUv, material.flags).rgb;
  }
  decoded.emissiveColor = computeEmissive(emissiveTexel, material.emissiveFactor.rgb, material.emissiveStrength);

  // KHR_materials_unlit: no BRDF to light, so no light to resample: the surface keeps its place in the
  // G-buffer (it is a valid surface for reprojection) but reflects nothing.
  if (material.flags & MATERIAL_FLAG_UNLIT)
    return RAB_EmptyMaterial();

  return decoded;
}

// ---- G-buffer ----

RAB_Surface rabLoadSurface(int2 pixelPosition, bool prevFrame, float depth, float4 uvAndUv1, float4 normalAndTangent, uint materialAndFlags)
{
  RAB_Surface surface = RAB_EmptySurface();

  // The depth buffer's own test for "no surface here": what the sky pass drew and every pixel the
  // opaque passes never covered.
  if (depth >= 1.0f)
    return surface;

  surface.viewDepth = viewDepthFromGBuffer(depth, CAMERA_Z_NEAR, CAMERA_Z_FAR);

  float3 cameraPosition;
  if (prevFrame)
  {
    surface.worldPos = rabPreviousWorldPosition(pixelPosition, depth);
    cameraPosition = rabPreviousCameraPosition();
  }
  else
  {
    surface.worldPos = rabWorldPositionFromCameraRay(pixelPosition, surface.viewDepth);
    cameraPosition = g_frameData.renderCameraPosition.xyz;
  }
  surface.viewDir = normalize(cameraPosition - surface.worldPos);

  // The G-buffer stores one normal and one tangent, both as octahedral pairs packed into the same
  // channel. The stored normal is the interpolated one: a geometric normal apart from the material's
  // normal map is what the engine has, and it is what the light samples are tested against.
  const float3 interpolatedNormal = decodeOctahedral(normalAndTangent.xy);
  const float3 tangentW = decodeOctahedral(normalAndTangent.zw);
  const float tangentSign = (materialAndFlags & (1u << 16)) ? -1.0f : 1.0f;
  const bool isFrontFace = ((materialAndFlags >> 17) & 1u) == 0;
  const uint materialIndex = materialAndFlags & 0xFFFFu;

  const float2 uv = uvAndUv1.xy;
  const float2 uv1 = uvAndUv1.zw;

  surface.geoNormal = flipNormalForBackface(normalize(interpolatedNormal), isFrontFace);
  surface.normal = surface.geoNormal;

  const GpuMaterialData material = g_materials[materialIndex];
  surface.material = rabDecodeMaterial(material, uv, uv1);

  if (material.flags & MATERIAL_FLAG_HAS_NORMAL)
  {
    const float2 normalUv = resolveMaterialUv(uv, uv1, material.normalTransform);
    const float3 normalTexel = sampleMaterialTexture(material.normalTextureIndex, normalUv, material.flags).xyz;
    surface.normal = applyNormalMap(surface.geoNormal, tangentW, tangentSign, normalTexel, material.normalScale);
  }

  surface.diffuseProbability = RAB_GetSurfaceDiffuseProbability(surface);
  return surface;
}

// The surface a pixel of the current or the previous frame carries, or an invalid surface for
// everything the geometry pass never covered.
RAB_Surface RAB_GetGBufferSurface(int2 pixelPosition, bool prevFrame)
{
  RAB_Surface surface = RAB_EmptySurface();

  if (any(pixelPosition < int2(0, 0)) || any(pixelPosition >= int2(g_frameData.resolution)))
    return surface;

  if (prevFrame)
  {
    return rabLoadSurface(pixelPosition, true, g_prevSceneDepth.Load(int3(pixelPosition, 0)), g_prevGbufferUv.Load(int3(pixelPosition, 0)),
                          g_prevGbufferNormalTangent.Load(int3(pixelPosition, 0)), g_prevGbufferMaterial.Load(int3(pixelPosition, 0)));
  }

  return rabLoadSurface(pixelPosition, false, g_sceneDepth.Load(int3(pixelPosition, 0)), g_gbufferUv.Load(int3(pixelPosition, 0)),
                        g_gbufferNormalTangent.Load(int3(pixelPosition, 0)), g_gbufferMaterial.Load(int3(pixelPosition, 0)));
}

// The screen space motion of a pixel: the engine's motion vector texture carries the pixel delta of
// the surface it belongs to between the two frames (RG16_FLOAT, no depth), and the change of the
// linear depth the SDK's temporal reprojection expects in .z is derived from the same surface, not
// from the same screen position. Sampling the previous depth at the current pixel (the previous
// frame's other surface wherever the camera moved) makes the expected depth equal the previous
// frame's depth at this pixel by construction, so the depth similarity test always passes and wrong
// reservoirs survive on every smooth equally-oriented surface - light pools stuck to the screen.
// Instead the current surface is reprojected into the previous clip, and its previous linear depth
// is decoded the same way the surfaces decode theirs. That is the quantity the SDK documents: the
// resampling wants the previous frame's depth to be RAB_GetSurfaceLinearDepth + motion.z.
float3 RAB_GetScreenSpaceMotion(int2 pixelPosition)
{
  const float2 screenSpaceMotion = g_motionVectors.Load(int3(pixelPosition, 0));
  const float currentLinearDepth = viewDepthFromGBuffer(g_sceneDepth.Load(int3(pixelPosition, 0)), CAMERA_Z_NEAR, CAMERA_Z_FAR);

  // Behind the previous camera there is no history to reuse: report the far plane so the expected
  // depth misses every real surface and the resampling takes the disocclusion path.
  float previousLinearDepth = BACKGROUND_DEPTH;
  const float3 worldPosition = rabWorldPositionFromCameraRay(pixelPosition, currentLinearDepth);
  const float4 previousClip = mul(float4(worldPosition, 1.0f), g_frameData.prevRenderViewProj);
  if (previousClip.w > 0.0f)
    previousLinearDepth = viewDepthFromGBuffer(saturate(previousClip.z / previousClip.w), CAMERA_Z_NEAR, CAMERA_Z_FAR);

  return float3(screenSpaceMotion, previousLinearDepth - currentLinearDepth);
}

// ---- BRDF ----

// The tangent frame of a surface, built from its shading normal. ReSTIR DI only ever evaluates an
// isotropic BRDF, and for those any frame around the normal is as good as the mesh's own tangent.
float3 rabWorldToTangent(RAB_Surface surface, float3 worldDirection)
{
  return mul(ml::Geometry::GetBasis(surface.normal), worldDirection);
}

float3 rabTangentToWorld(RAB_Surface surface, float3 tangentDirection)
{
  const float3x3 tangentFrame = ml::Geometry::GetBasis(surface.normal);
  return tangentDirection.x * tangentFrame[0] + tangentDirection.y * tangentFrame[1] + tangentDirection.z * tangentFrame[2];
}

// The BRDF of the surface times the cosine of the light direction, the form the SDK's weights want it
// in: the diffuse lobe scaled by the albedo plus the specular lobe. The evaluation is the engine's own
// (the ml::BRDF::DirectLighting call the deferred shading pass shades its surfaces with), so a light
// sample weighs the way that surface would shade it.
float3 RAB_SurfaceEvaluateBrdfTimesNoL(RAB_Surface surface, float3 lightDirection)
{
  // A sample below the geometric horizon of the surface contributes nothing, however far the normal
  // map tilts the shading normal.
  if (dot(lightDirection, surface.geoNormal) <= 0.0f)
    return float3(0.0f, 0.0f, 0.0f);

  float3 diffuse;
  float3 specular;
  ml::BRDF::DirectLighting(surface.normal, lightDirection, surface.viewDir, surface.material.specularF0,
                           max(surface.material.roughness, kMinRoughness), diffuse, specular);

  return diffuse * surface.material.diffuseAlbedo + specular;
}

// A direction sampled from the surface's BRDF, the diffuse or the specular lobe depending on the
// surface's diffuse probability. The weights of the resampling use this only for the BRDF stream of
// the initial sampling, which stays empty in this integration (see RAB_TraceRayForLocalLight), but the
// MIS weight of a light sample is evaluated against it.
bool RAB_SurfaceImportanceSampleBrdf(RAB_Surface surface, inout RTXDI_RandomSamplerState rng, out float3 direction)
{
  const float lobeSelector = RTXDI_GetNextRandom(rng);
  const float2 lobeRandom = float2(RTXDI_GetNextRandom(rng), RTXDI_GetNextRandom(rng));
  const float roughness = max(surface.material.roughness, kMinRoughness);

  if (lobeSelector < surface.diffuseProbability)
  {
    direction = rabTangentToWorld(surface, ml::ImportanceSampling::Cosine::GetRay(lobeRandom));
  }
  else
  {
    const float3 viewDirectionTangent = rabWorldToTangent(surface, surface.viewDir);
    const float3 halfVectorTangent = ml::ImportanceSampling::VNDF::GetRay(lobeRandom, float2(roughness, roughness), viewDirectionTangent);
    direction = reflect(-surface.viewDir, rabTangentToWorld(surface, halfVectorTangent));
  }

  return dot(surface.normal, direction) > 0.0f;
}

// The probability density of the BRDF sampling for a direction, in the same blend of the two lobes.
float RAB_SurfaceEvaluateBrdfPdf(RAB_Surface surface, float3 direction)
{
  const float cosine = saturate(dot(surface.normal, direction));
  if (cosine <= 0.0f)
    return 0.0f;

  const float diffusePdf = cosine / ml::Math::Pi(1.0f);

  const float3 halfVector = normalize(direction + surface.viewDir);
  const float3 viewDirectionTangent = rabWorldToTangent(surface, surface.viewDir);
  const float roughness = max(surface.material.roughness, kMinRoughness);
  const float specularPdf = ml::ImportanceSampling::VNDF::GetPDF(viewDirectionTangent, saturate(dot(surface.normal, halfVector)), roughness);

  return lerp(specularPdf, diffusePdf, surface.diffuseProbability);
}

#endif // RAB_SURFACE_HLSLI

// RAB_Material.hlsli — the material the SDK's resampling weighs its light samples with.
//
// ReSTIR DI needs three numbers from a surface: how much light it reflects diffusely, how much it
// reflects specularly at normal incidence, and how wide that specular lobe is. The engine's material
// model carries more layers (clearcoat, sheen, anisotropy) that none of those three depend on, so
// they are not part of this struct.

#ifndef RAB_MATERIAL_HLSLI
#define RAB_MATERIAL_HLSLI

#include "Rtxdi/Utils/Color.hlsli"
#include "Rtxdi/Utils/Math.hlsli"

// The floor for the BRDF's roughness. A mirror sharp lobe is a delta the light sampling cannot
// integrate, so everything smoother than this is shaded as this.
static const float kMinRoughness = 0.03f;

struct RAB_Material
{
  float3 diffuseAlbedo;
  float3 specularF0;
  float roughness;
  float3 emissiveColor;
};

RAB_Material RAB_EmptyMaterial()
{
  return (RAB_Material)0;
}

float3 RAB_GetDiffuseAlbedo(RAB_Material material)
{
  return material.diffuseAlbedo;
}

float3 RAB_GetSpecularF0(RAB_Material material)
{
  return material.specularF0;
}

float RAB_GetRoughness(RAB_Material material)
{
  return material.roughness;
}

float3 RAB_GetEmissiveColor(RAB_Material material)
{
  return material.emissiveColor;
}

// Whether two surfaces are close enough in material that the spatial resampling may reuse a light
// reservoir across them. Relative thresholds, so they hold at any brightness.
bool RAB_AreMaterialsSimilar(RAB_Material first, RAB_Material second)
{
  if (!RTXDI_CompareRelativeDifference(first.roughness, second.roughness, 0.5f))
    return false;

  if (abs(RTXDI_Luminance(first.specularF0) - RTXDI_Luminance(second.specularF0)) > 0.25f)
    return false;

  if (abs(RTXDI_Luminance(first.diffuseAlbedo) - RTXDI_Luminance(second.diffuseAlbedo)) > 0.25f)
    return false;

  return true;
}

#endif // RAB_MATERIAL_HLSLI

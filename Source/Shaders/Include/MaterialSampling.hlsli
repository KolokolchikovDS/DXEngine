// The material texture lookup several shaders share: the surface evaluation (Include/Surface.hlsli)
// and the ray tracing passes that have to alpha test a hit. The includer declares the bindless table
// (g_textures, space1) and the four material samplers this picks from.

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

// The alpha a mask material is *tested* by, read at a level the camera cannot move. The colour keeps
// its own sample and level; only the coverage decision is taken on the clamped one.
float materialAlphaMask(uint textureIndex, float2 uv, uint materialFlags)
{
  Texture2D tex = g_textures[textureIndex];
  if (materialFlags & MATERIAL_FLAG_SAMPLER_POINT)
  {
    if (materialFlags & MATERIAL_FLAG_SAMPLER_CLAMP)
      return tex.SampleLevel(g_pointClampSampler, uv, min(tex.CalculateLevelOfDetail(g_pointClampSampler, uv), ALPHA_MASK_MAX_MIP)).a;
    return tex.SampleLevel(g_pointWrapSampler, uv, min(tex.CalculateLevelOfDetail(g_pointWrapSampler, uv), ALPHA_MASK_MAX_MIP)).a;
  }
  if (materialFlags & MATERIAL_FLAG_SAMPLER_CLAMP)
    return tex.SampleLevel(g_linearClampSampler, uv, min(tex.CalculateLevelOfDetail(g_linearClampSampler, uv), ALPHA_MASK_MAX_MIP)).a;
  return tex.SampleLevel(g_linearSampler, uv, min(tex.CalculateLevelOfDetail(g_linearSampler, uv), ALPHA_MASK_MAX_MIP)).a;
}

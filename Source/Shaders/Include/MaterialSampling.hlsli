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

// Engine glue for vendored XeGTAO (External/XeGTAO, MIT, archived upstream).
// Bending/normal-generation paths stay off: we feed our own view-space
// normals (SceneNormals, packed xyz * 0.5 + 0.5) and compute Hilbert noise
// in-shader (no LUT texture). Bent normals are disabled (AO term only).
#pragma once

// XeGTAO.hlsli references VA_SATURATE from its sample framework (vaShared.hlsl)
// in the R11G11B10 helpers; provide the equivalent locally (External untouched).
#ifndef VA_SATURATE
#define VA_SATURATE saturate
#endif

// Use the constant-buffer values for every heuristic (not the hardcoded
// defaults), so tuning flows from our settings instead of the vendor header.
#define XE_GTAO_USE_DEFAULT_CONSTANTS 0

#include "XeGTAO.h"
#include "XeGTAO.hlsli"

// View-space normal from our RGBA8 normal target (matches packViewNormal).
float3 xegtaoLoadNormal(Texture2D<float4> normals, int2 pos)
{
  float3 packedNormal = normals.Load(int3(pos, 0)).xyz * 2.0f - 1.0f;
  if (dot(packedNormal, packedNormal) < 1e-6f)
    return float3(0.0f, 0.0f, -1.0f);
  return normalize(packedNormal);
}

// Hilbert curve driving the R2 quasi-random sequence (no TAA here, so the
// temporal index is always 0: stable across frames, no swimming).
float2 xegtaoSpatioTemporalNoise(uint2 pixCoord)
{
  uint noiseIndex = HilbertIndex(pixCoord.x, pixCoord.y);
  return frac(0.5f + float(noiseIndex) * float2(0.75487766624669276005f, 0.5698402909980532659114f));
}

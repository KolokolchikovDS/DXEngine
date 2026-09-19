// Procedural cloud noise: the base shape, the detail noise and the weather map are all built from
// these two primitives (gradient noise and cell noise), so the generator passes and, later, the
// march share one definition of them. Every lattice wraps at the requested frequency, which makes
// the generated textures tileable and lets the march sample them with a wrapping address mode.

#ifndef CLOUDS_HLSLI
#define CLOUDS_HLSLI

// Hash of a lattice cell: the same cell always yields the same value, so the noise is stable
// across passes and runs and identical wherever it is evaluated.
uint3 cloudHashCell(int3 cell)
{
  uint3 state = asuint(cell);
  state = state * 1664525u + 1013904223u;
  state.x += state.y * state.z;
  state.y += state.z * state.x;
  state.z += state.x * state.y;
  state ^= state >> 16u;
  state.x += state.y * state.z;
  state.y += state.z * state.x;
  state.z += state.x * state.y;
  return state;
}

// Jitter of a cell in [0, 1) per component, taken from the top bits so the conversion to float is
// exact.
float3 cloudHashToUnitCell(int3 cell)
{
  const uint3 hash = cloudHashCell(cell) >> 8u;
  return float3(hash) * (1.0f / 16777216.0f);
}

// Gradient of a lattice point, hashed to a direction rather than to three independent components
// so that no axis is preferred.
float3 cloudHashToGradient(int3 cell)
{
  const uint3 hash = cloudHashCell(cell) >> 8u;
  const float3 component   = float3(hash) * (2.0f / 16777215.0f) - 1.0f;
  const float lengthSquared = dot(component, component);
  return lengthSquared > 1e-6f ? component * rsqrt(lengthSquared) : float3(0.0f, 1.0f, 0.0f);
}

// Positive modulo: a cell just outside the lattice falls back onto the opposite side, which is
// what makes the noise tile.
int3 cloudWrapCell(int3 cell, int cellCount)
{
  return ((cell % cellCount) + cellCount) % cellCount;
}

// Distance to the nearest jittered cell centre, in [0, 1]. The 3x3x3 neighbourhood around the
// sample always contains the nearest centre of a jittered lattice, which is what keeps the result
// continuous.
float cloudWorleyDistance(float3 position, uint frequency)
{
  const int cellCount = int(frequency);
  const float3 scaled = position * float(frequency);
  const int3 base     = int3(floor(scaled));

  float closest = 10.0f;
  for (int offsetZ = -1; offsetZ <= 1; ++offsetZ)
  {
    for (int offsetY = -1; offsetY <= 1; ++offsetY)
    {
      for (int offsetX = -1; offsetX <= 1; ++offsetX)
      {
        const int3 offset = int3(offsetX, offsetY, offsetZ);
        const float3 centre = float3(base + offset) + cloudHashToUnitCell(cloudWrapCell(base + offset, cellCount));
        closest = min(closest, length(scaled - centre));
      }
    }
  }
  return saturate(closest);
}

// Cell noise at three doubling frequencies, weighted the way the cloud literature does: the coarse
// octave carries the shape, the finer ones the detail. The distance is inverted, which turns the
// cell structure into blobs.
float cloudWorleyFbm(float3 position, uint frequency)
{
  return 0.625f * (1.0f - cloudWorleyDistance(position, frequency)) +
         0.25f * (1.0f - cloudWorleyDistance(position, frequency * 2)) +
         0.125f * (1.0f - cloudWorleyDistance(position, frequency * 4));
}

float cloudPerlinCorner(int3 base, int3 offset, int cellCount, float3 local)
{
  return dot(cloudHashToGradient(cloudWrapCell(base + offset, cellCount)), local - float3(offset));
}

// Trilinearly blended gradients of a wrapping lattice, in [-1, 1]: the smooth half of the noise.
float cloudPerlin(float3 position, uint frequency)
{
  const int cellCount = int(frequency);
  const float3 scaled = position * float(frequency);
  const int3 base     = int3(floor(scaled));
  const float3 local  = scaled - float3(base);
  const float3 fade   = local * local * local * (local * (local * 6.0f - 15.0f) + 10.0f);

  const float4 planeZ0 = float4(cloudPerlinCorner(base, int3(0, 0, 0), cellCount, local),
                                cloudPerlinCorner(base, int3(1, 0, 0), cellCount, local),
                                cloudPerlinCorner(base, int3(0, 1, 0), cellCount, local),
                                cloudPerlinCorner(base, int3(1, 1, 0), cellCount, local));
  const float4 planeZ1 = float4(cloudPerlinCorner(base, int3(0, 0, 1), cellCount, local),
                                cloudPerlinCorner(base, int3(1, 0, 1), cellCount, local),
                                cloudPerlinCorner(base, int3(0, 1, 1), cellCount, local),
                                cloudPerlinCorner(base, int3(1, 1, 1), cellCount, local));

  const float2 blended = lerp(lerp(planeZ0.xy, planeZ0.zw, fade.y), lerp(planeZ1.xy, planeZ1.zw, fade.y), fade.z);
  return lerp(blended.x, blended.y, fade.x);
}

// Gradient noise at halving amplitudes, remapped to [0, 1] so that every noise here is used the
// same way. The sum is not normalised by the amplitude total: the first octave dominates, which
// is what keeps the contrast of the field (normalising would squeeze it into the middle of the
// range and leave the coverage thresholds nothing to work with). A few percent of the field
// reaches either bound, which is what a weather map wants - fully covered and cloudless regions.
float cloudPerlinFbm(float3 position, uint frequency, uint octaves)
{
  float value     = 0.0f;
  float amplitude = 1.0f;
  for (uint octave = 0; octave < octaves; ++octave)
  {
    value += amplitude * cloudPerlin(position, frequency << octave);
    amplitude *= 0.5f;
  }
  return saturate(value + 0.5f);
}

// The base shape of a cloud (Schneider's Perlin-Worley): the gradient noise pushed apart by the
// cell noise, which is what gives a billow its dense core and its eroded edges.
float cloudPerlinWorley(float3 position, uint frequency)
{
  const float gradient = cloudPerlinFbm(position, frequency, 4);
  const float cells    = cloudWorleyFbm(position, frequency);
  return saturate((gradient - cells) / max(1.0f - cells, 1e-4f));
}

#endif

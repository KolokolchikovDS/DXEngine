// Procedural cloud noise: the base shape, the detail noise and the weather map are all built from
// these two primitives (gradient noise and cell noise), so the generator passes and, later, the
// march share one definition of them. Every lattice wraps at the requested frequency, which makes
// the generated textures tileable and lets the march sample them with a wrapping address mode.

#ifndef CLOUDS_HLSLI
#define CLOUDS_HLSLI

#include "EngineSettings.h"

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

// The base shape of a cloud: the gradient noise pushed apart by the cell noise, which is what
// gives a billow its dense core and its eroded edges. The cell noise is mixed in at a reduced
// weight - at full weight it eats the soft edges of the gradient field away and leaves the sky
// with holes no coverage can fill.
float cloudBaseShape(float gradient, float cells)
{
  const float eroded = cells * CLOUDS_SHAPE_EROSION;
  return saturate((gradient - eroded) / max(1.0f - eroded, 1e-4f));
}

// ================================ The cloud layer ================================
// The layer sits in the same planet centric kilometers as the atmosphere, so it bends with the
// planet; the noise fields live in world space (meters, ground at y = 0), so the clouds stay put
// while the camera moves under them.

// World position of a planet centric sample.
float3 planetToWorldPosition(float3 planetPosition)
{
  return float3(planetPosition.x, planetPosition.y - ATMOSPHERE_BOTTOM_RADIUS_KM, planetPosition.z) / ATMOSPHERE_WORLD_TO_KM;
}

// Altitude fraction inside the layer: 0 at its bottom, 1 at its top.
float cloudHeightFraction(float3 planetPosition)
{
  const float altitude = length(planetPosition) - ATMOSPHERE_BOTTOM_RADIUS_KM;
  return saturate((altitude - CLOUDS_LAYER_BOTTOM_KM) / (CLOUDS_LAYER_TOP_KM - CLOUDS_LAYER_BOTTOM_KM));
}

// Nearest and furthest intersection of a ray with a sphere, or false when it misses it: the layer
// is a shell, and an interval needs both roots where the atmosphere only ever wants the nearest.
bool raySphereInterval(float3 origin, float3 direction, float3 center, float radius, out float nearDistance, out float farDistance)
{
  nearDistance = 0.0f;
  farDistance  = 0.0f;

  const float3 centerToOrigin = origin - center;
  const float quadraticA      = dot(direction, direction);
  const float quadraticB      = 2.0f * dot(direction, centerToOrigin);
  const float quadraticC      = dot(centerToOrigin, centerToOrigin) - radius * radius;
  const float discriminant    = quadraticB * quadraticB - 4.0f * quadraticA * quadraticC;
  if (discriminant < 0.0f || quadraticA == 0.0f)
    return false;

  const float root = sqrt(discriminant);
  nearDistance = (-quadraticB - root) / (2.0f * quadraticA);
  farDistance  = (-quadraticB + root) / (2.0f * quadraticA);
  return true;
}

// Interval of a ray inside the shell between the two spheres, as the difference of the two balls:
// a camera below the layer, inside it and above it all fall out of the same arithmetic, and the
// result is empty for a ray that never enters the shell. A ray that dives into the planet reaches
// the shell on the far side of it, where there is nothing to march, and is rejected as well.
bool cloudLayerInterval(float3 origin, float3 direction, float bottomRadius, float topRadius, out float entryDistance, out float exitDistance)
{
  entryDistance = 0.0f;
  exitDistance  = 0.0f;

  const float3 planetCenter = float3(0.0f, 0.0f, 0.0f);

  float outerNear = 0.0f;
  float outerFar  = 0.0f;
  if (!raySphereInterval(origin, direction, planetCenter, topRadius, outerNear, outerFar))
    return false;

  entryDistance = max(outerNear, 0.0f);
  exitDistance  = outerFar;

  float innerNear = 0.0f;
  float innerFar  = 0.0f;
  if (raySphereInterval(origin, direction, planetCenter, bottomRadius, innerNear, innerFar) && innerFar > 0.0f)
  {
    if (innerNear < 0.0f)
      entryDistance = max(entryDistance, innerFar); // the origin is below the layer: it enters at the planet's surface
    else
      exitDistance = min(exitDistance, innerNear); // the origin is above the planet: it leaves the layer there
  }

  if (exitDistance <= entryDistance)
    return false;

  float groundNear = 0.0f;
  float groundFar  = 0.0f;
  if (raySphereInterval(origin, direction, planetCenter, ATMOSPHERE_BOTTOM_RADIUS_KM, groundNear, groundFar) &&
      groundFar > 0.0f && groundNear < entryDistance)
    return false;

  return true;
}

// Weather of a column of the layer: how much of it the cloud covers, which kind of cloud it grows
// into and how fine its structure is. Read once per ray rather than per sample - a climb of a few
// kilometers barely moves the column across the map.
struct CloudColumn
{
  float coverage;
  float type;
  float variation;
};

CloudColumn cloudColumn(float3 worldPosition, Texture2D<float4> weatherMap, SamplerState linearWrap)
{
  const float4 weather = weatherMap.SampleLevel(linearWrap, worldPosition.xz / (CLOUDS_WEATHER_TILE_KM * 1000.0f), 0.0f);

  CloudColumn column;
  column.coverage  = weather.r;
  column.type      = weather.g;
  column.variation = weather.b;
  return column;
}

// The dense part of a cloud reaches neither the bottom of the layer nor its top, and how much of
// the layer it fills is what separates a stratus deck from a cumulus.
float cloudHeightGradient(float heightFraction, CloudColumn column)
{
  const float top = lerp(CLOUDS_PROFILE_TOP_STRATUS, CLOUDS_PROFILE_TOP_CUMULUS, column.type);
  return smoothstep(0.0f, CLOUDS_PROFILE_FADE, heightFraction) *
         (1.0f - smoothstep(top - CLOUDS_PROFILE_FADE, top, heightFraction));
}

// Density of the medium at a point of the layer, in [0, 1]: the base shape noise carved by the
// coverage of its column and by the height profile of the layer. The detail erosion is optional
// because the light march does not need it - it is the expensive half of the density.
float cloudDensity(CloudColumn column,
                   float heightFraction,
                   float3 worldPosition,
                   Texture3D<float4> shapeNoise,
                   Texture3D<float4> detailNoise,
                   SamplerState linearWrap,
                   bool withDetail)
{
  const float4 shape = shapeNoise.SampleLevel(linearWrap, worldPosition / (CLOUDS_SHAPE_TILE_KM * 1000.0f), 0.0f);

  // The cell noise octave the height asks for: the coarse one at the foot of the cloud and the
  // finer ones higher up, which is what narrows a billow toward its top.
  const float midBlend  = saturate(heightFraction * CLOUDS_SHAPE_HEIGHT_BLEND);
  const float highBlend = saturate(heightFraction * CLOUDS_SHAPE_HEIGHT_BLEND - 1.0f);
  const float cells     = lerp(shape.g, lerp(shape.b, shape.a, highBlend), midBlend);

  // The shape of the billow: the gradient noise of the red channel carved by that cell octave.
  const float baseShape = cloudBaseShape(shape.r, cells);

  // Coverage of this column: the weather map stretched over CLOUDS_COVERAGE of the sky, thinned by
  // its own fine variation. How much of the shape it lets through is what makes a sky partly
  // cloudy instead of all or nothing.
  const float coverage = saturate((column.coverage - (1.0f - CLOUDS_COVERAGE)) / CLOUDS_COVERAGE_SPAN) *
                         lerp(CLOUDS_VARIATION_FLOOR, 1.0f, column.variation);

  // The height profile shapes the billow rather than the coverage: the same cloud is dense at its
  // foot and frays toward the top of the layer.
  float density = saturate((baseShape - (1.0f - coverage)) / max(coverage, 1e-4f)) *
                  cloudHeightGradient(heightFraction, column);

  if (withDetail && density > 0.0f)
  {
    // Detail erosion: the cell noise at a much smaller tile cuts the edges of the billow away.
    const float detail = detailNoise.SampleLevel(linearWrap, worldPosition / (CLOUDS_DETAIL_TILE_KM * 1000.0f), 0.0f).r;
    density = saturate((density - detail * CLOUDS_DETAIL_STRENGTH) / (1.0f - detail * CLOUDS_DETAIL_STRENGTH));
  }

  return density;
}

// Transmittance of the sun light through the cloud, from the sample toward the sun: what shades a
// billow that stands between the light and the eye. The march starts on the sample itself and stops
// once the light cannot get through any more.
float3 cloudSunTransmittance(CloudColumn column,
                             float3 planetPosition,
                             float3 sunDirection,
                             Texture3D<float4> shapeNoise,
                             Texture3D<float4> detailNoise,
                             SamplerState linearWrap,
                             uint stepCount)
{
  static const float c_opacityCutoff = 5.0f;

  // The planet shadows the light before it can leave the layer: the same test the atmosphere's own
  // march makes, so a cloud and the air around it go dark at the same moment.
  float groundNear = 0.0f;
  float groundFar  = 0.0f;
  if (raySphereInterval(planetPosition,
                        sunDirection,
                        float3(0.0f, 0.0f, 0.0f),
                        ATMOSPHERE_BOTTOM_RADIUS_KM,
                        groundNear,
                        groundFar) &&
      groundFar > 0.0f)
    return 0.0f;

  // How far the light travels inside the layer: the sample sits in it, so the ray leaves the outer
  // shell at its far root.
  float layerNear = 0.0f;
  float layerFar  = 0.0f;
  if (!raySphereInterval(planetPosition,
                         sunDirection,
                         float3(0.0f, 0.0f, 0.0f),
                         ATMOSPHERE_BOTTOM_RADIUS_KM + CLOUDS_LAYER_TOP_KM,
                         layerNear,
                         layerFar))
    return 1.0f;

  const float stepLength = max(layerFar, 0.0f) / float(stepCount);

  float opticalDepth = 0.0f;
  float3 position    = planetPosition;
  for (uint step = 0; step < stepCount; ++step)
  {
    position += sunDirection * stepLength;
    opticalDepth += cloudDensity(column, cloudHeightFraction(position), planetToWorldPosition(position),
                                 shapeNoise, detailNoise, linearWrap, false);
    if (opticalDepth * CLOUDS_EXTINCTION * stepLength > c_opacityCutoff)
      break;
  }

  return exp(-opticalDepth * CLOUDS_EXTINCTION * stepLength);
}

// Henyey-Greenstein phase of a droplet cloud: the scattering of the light toward the eye as a
// function of the angle to the sun.
float cloudHenyeyGreenstein(float cosTheta, float anisotropy)
{
  const float anisotropySquared = anisotropy * anisotropy;
  const float denominator       = 1.0f + anisotropySquared - 2.0f * anisotropy * cosTheta;
  return (1.0f - anisotropySquared) / (4.0f * 3.14159265358979323846f * pow(max(denominator, 1e-4f), 1.5f));
}

// The phase the march uses: a strongly forward lobe and a weak backward one, blended, then mixed
// with an isotropic phase so that the side facing away from the sun keeps its ambient.
float cloudPhaseValue(float cosTheta)
{
  const float forward = cloudHenyeyGreenstein(cosTheta, CLOUDS_PHASE_FORWARD_G);
  const float backward = cloudHenyeyGreenstein(cosTheta, CLOUDS_PHASE_BACK_G);
  const float isotropic = 1.0f / (4.0f * 3.14159265358979323846f);
  return lerp(lerp(forward, backward, 0.5f), isotropic, CLOUDS_PHASE_ISOTROPIC);
}

// What the sun light has left after the cloud layer at a point of the ground, looked up in the map
// the cloud shadow pass filled: one texel of it is a column of the layer walked along the sun, so
// the lookup is the world position itself. Outside the square the map covers, nothing is shadowed.
float cloudLayerShadow(float3 worldPosition,
                       Texture2D<float> shadowMap,
                       SamplerState linearClamp,
                       float2 mapCenter,
                       float mapExtent,
                       bool enabled)
{
  if (!enabled)
    return 1.0f;

  const float2 uv = (worldPosition.xz - mapCenter) / mapExtent + 0.5f;

  // The map follows the camera, so its edge is a straight line across the world. Ease the shadow
  // back to the sun over the last stretch of it rather than ending it with a visible step.
  const float2 edgeDistance = min(uv, 1.0f - uv) * mapExtent;
  const float edgeFade = saturate(min(edgeDistance.x, edgeDistance.y) / CLOUDS_SHADOW_EDGE_FADE_METERS);
  if (edgeFade <= 0.0f)
    return 1.0f;

  // A shadow is not black: the share the layer scatters on comes from the sky around it, see
  // CLOUDS_SHADOW_MIN_TRANSMITTANCE.
  const float shadowed = lerp(CLOUDS_SHADOW_MIN_TRANSMITTANCE, 1.0f, shadowMap.SampleLevel(linearClamp, saturate(uv), 0.0f));
  return lerp(1.0f, shadowed, edgeFade);
}

#endif

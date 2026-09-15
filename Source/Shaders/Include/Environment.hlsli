// Shared helpers for baking the environment cubemaps from an equirectangular source.
// The face basis follows the Direct3D cube convention, so the faces written here
// match the cube views nvrhi creates for the radiance and irradiance textures.

#ifndef ENVIRONMENT_HLSLI
#define ENVIRONMENT_HLSLI

#include "EngineSettings.h"

static const float c_pi = 3.14159265358979323846f;

// faceUv is in [0, 1] with the origin at the upper-left corner of the face.
float3 cubeFaceDirection(uint face, float2 faceUv)
{
  const float x = faceUv.x * 2.0f - 1.0f;
  const float y = 1.0f - faceUv.y * 2.0f;

  float3 direction = 0.0f;
  if (face == 0)
    direction = float3(1.0f, y, -x);
  else if (face == 1)
    direction = float3(-1.0f, y, x);
  else if (face == 2)
    direction = float3(x, 1.0f, -y);
  else if (face == 3)
    direction = float3(x, -1.0f, y);
  else if (face == 4)
    direction = float3(x, y, 1.0f);
  else
    direction = float3(-x, y, -1.0f);

  return normalize(direction);
}

// Yaw rotation of a world space direction, shared by every consumer of the baked cubemaps.
float3 rotateEnvironmentDirection(float3 direction)
{
  const float angle  = radians(ENVIRONMENT_ROTATION_DEGREES);
  const float sine   = sin(angle);
  const float cosine = cos(angle);
  return float3(direction.x * cosine - direction.z * sine, direction.y, direction.x * sine + direction.z * cosine);
}

// Equirectangular source lookup: u wraps around the pole axis, v runs from the zenith down.
float2 equirectUv(float3 direction)
{
  const float azimuth = atan2(direction.z, direction.x);
  const float polar   = acos(clamp(direction.y, -1.0f, 1.0f));
  return float2(azimuth / (2.0f * c_pi) + 0.5f, saturate(polar / c_pi));
}

float radicalInverseVdC(uint bits)
{
  bits = (bits << 16u) | (bits >> 16u);
  bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
  bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
  bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
  bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
  return float(bits) * 2.3283064365386963e-10f;
}

float2 hammersley(uint index, uint count)
{
  return float2(float(index) / float(count), radicalInverseVdC(index));
}

// GGX importance sampling around the given normal, used to prefilter the radiance chain.
float3 importanceSampleGgx(float2 xi, float3 normal, float roughness)
{
  const float alpha    = roughness * roughness;
  const float phi      = 2.0f * c_pi * xi.x;
  const float cosTheta = sqrt((1.0f - xi.y) / (1.0f + (alpha * alpha - 1.0f) * xi.y));
  const float sinTheta = sqrt(saturate(1.0f - cosTheta * cosTheta));

  const float3 sample       = float3(sinTheta * cos(phi), sinTheta * sin(phi), cosTheta);
  const float3 up           = abs(normal.z) < 0.999f ? float3(0.0f, 0.0f, 1.0f) : float3(1.0f, 0.0f, 0.0f);
  const float3 tangent      = normalize(cross(up, normal));
  const float3 bitangent    = cross(normal, tangent);

  return normalize(tangent * sample.x + bitangent * sample.y + normal * sample.z);
}

#endif

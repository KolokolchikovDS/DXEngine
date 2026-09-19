#pragma once

#include "Culling.hlsli"
#include "Lod.hlsli"
#include "Hash.hlsli"


float4 decodeRotation(int16_t rotX, int16_t rotY, int16_t rotZ)
{
  float3 axis = float3(rotX, rotY, rotZ) * (1.0f / QUATERNION_COMPONENT_SCALE);
  float w     = sqrt(max(0.0f, 1.0f - dot(axis, axis)));
  return float4(axis, w);
}

float3 decodeScale(uint16_t scaleX, uint16_t scaleY, uint16_t scaleZ)
{
  return float3(f16tof32(scaleX), f16tof32(scaleY), f16tof32(scaleZ));
}

float2 resolveMaterialUv(float2 uv0, float2 uv1, GpuUvTransform transform)
{
  float2 uv = transform.texCoord == 1 ? uv1 : uv0;
  // Identity fast path: materials without KHR_texture_transform skip the trig.
  if (transform.rotation == 0.0f && all(transform.offset == 0.0f) && all(transform.scale == 1.0f))
    return uv;
  // Spec order: offset + R(rotation) * S(scale) * uv.
  float cosR  = cos(transform.rotation);
  float sinR  = sin(transform.rotation);
  float2 scaled = uv * transform.scale;
  return transform.offset + float2(cosR * scaled.x - sinR * scaled.y, sinR * scaled.x + cosR * scaled.y);
}

// View-space normal packed for the normal render target (xyz * 0.5 + 0.5).
float4 packViewNormal(float3 normalW, float4x4 viewMatrix)
{
  float3 normalV = normalize(mul(float4(normalW, 0.0f), viewMatrix).xyz);
  return float4(normalV * 0.5f + 0.5f, 1.0f);
}

// Linear view depth (meters) from a [0, 1] depth buffer tap, for the left handed perspective
// camera the engine builds (createPerspectiveFovLH, the far plane lands on 1). Same formula as
// viewDepthFromBuffer in Atmosphere.hlsli, kept here so the lit passes can validate history
// reprojections without pulling the whole atmosphere model in.
float viewDepthFromGBuffer(float depth, float nearPlane, float farPlane)
{
  return nearPlane * farPlane / max(farPlane - depth * (farPlane - nearPlane), 1e-6f);
}

float4x4 buildWorldMatrix(float3 position, float4 rotation, float3 scale)
{
  float x = rotation.x;
  float y = rotation.y;
  float z = rotation.z;
  float w = rotation.w;

  float r00 = 1.0f - 2.0f * (y * y + z * z);
  float r01 = 2.0f * (x * y + z * w);
  float r02 = 2.0f * (x * z - y * w);
  float r10 = 2.0f * (x * y - z * w);
  float r11 = 1.0f - 2.0f * (x * x + z * z);
  float r12 = 2.0f * (y * z + x * w);
  float r20 = 2.0f * (x * z + y * w);
  float r21 = 2.0f * (y * z - x * w);
  float r22 = 1.0f - 2.0f * (x * x + y * y);

  return float4x4(
      float4(scale.x * r00, scale.x * r01, scale.x * r02, 0.0f),
      float4(scale.y * r10, scale.y * r11, scale.y * r12, 0.0f),
      float4(scale.z * r20, scale.z * r21, scale.z * r22, 0.0f),
      float4(position, 1.0f));
}
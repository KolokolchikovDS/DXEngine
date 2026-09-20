#include "SharedRenderTypes.h"

// The camera helpers (far plane position of a screen ray, view depth from a depth buffer value) come
// with the atmosphere header; this shader needs neither the sky nor the multiple scattering input.
#define ATMOSPHERE_NO_MULTIPLE_SCATTERING
#include <Include/Atmosphere.hlsli>

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

RaytracingAccelerationStructure g_sceneTlas : register(t0);
Texture2D<float> g_sceneDepth : register(t1);
SamplerState g_pointClampSampler : register(s0);
RWTexture2D<float4> g_rtDebug : register(u0);

// Debug view of the scene as the acceleration structure holds it: one primary ray per pixel,
// compared against the depth the rasterizer wrote for that same pixel. Green is the two agreeing,
// yellow that the ray found geometry here and the rasterizer drew none, magenta that the rasterizer
// drew geometry the ray missed (or that the two disagree about how far it is), and blue that both
// see empty space. Anything but green points at the side of the frame that does not match, which is
// what makes this view the check of the ray tracing geometry.
static const float3 c_skyColor     = float3(0.08f, 0.16f, 0.32f);
static const float3 c_agreeColor   = float3(0.15f, 0.85f, 0.15f);
static const float3 c_rayOnlyColor = float3(0.90f, 0.85f, 0.15f);
static const float3 c_mismatchColor = float3(0.90f, 0.15f, 0.80f);

[numthreads(8, 8, 1)]
void CS(uint3 dispatchThreadId : SV_DispatchThreadID)
{
  const uint2 pixel = dispatchThreadId.xy;
  if (any(pixel >= (uint2)g_frameData.resolution))
    return;

  const float2 uv             = (float2(pixel) + 0.5f) / g_frameData.resolution;
  const float3 cameraPosition = g_frameData.renderCameraPosition.xyz;
  const float3 rayDirection   = normalize(farPlanePosition(g_frameData.renderCamera, uv) - cameraPosition);

  RayDesc ray;
  ray.Origin    = cameraPosition;
  ray.Direction = rayDirection;
  ray.TMin      = 0.0f;
  ray.TMax      = RT_DEBUG_VIEW_DISTANCE * 4.0f;

  RayQuery<RAY_FLAG_NONE> query;
  query.TraceRayInline(g_sceneTlas, RAY_FLAG_NONE, 0xFF, ray);
  while (query.Proceed())
  {
  }

  const bool rayHitGeometry  = query.CommittedStatus() == COMMITTED_TRIANGLE_HIT;
  const float rayDistance    = rayHitGeometry ? query.CommittedRayT() : 0.0f;

  const float depthSample      = g_sceneDepth.SampleLevel(g_pointClampSampler, uv, 0.0f);
  const bool rasterHasGeometry = depthSample < 1.0f;

  float3 color = c_skyColor;
  if (rayHitGeometry && rasterHasGeometry)
  {
    // The depth is a view space depth along the view direction while the ray reports the distance
    // along its own direction, so the depth is stretched back out to a distance. The projection maps a
    // view depth to depth = A * (1 - near / viewDepth); the engine stores the camera's row major matrix
    // transposed, and the shader loads it back transposed again, so the projection reaches the shader
    // as it was built: A at proj[2][2] and -near * A at proj[3][2]. Solving for the view depth never
    // names the far plane, whose term cancels to one in single precision.
    const float projectionA = g_frameData.renderCamera.proj[2][2];
    const float nearPlane   = -g_frameData.renderCamera.proj[3][2] / projectionA;
    const float viewDepth   = nearPlane / max(1.0f - depthSample / projectionA, 1e-6f);

    const float3 viewForward   = normalize(farPlanePosition(g_frameData.renderCamera, float2(0.5f, 0.5f)) - cameraPosition);
    const float rasterDistance = viewDepth / max(dot(rayDirection, viewForward), 1e-3f);

    // Both sides describe the same surface, so the distances have to agree; the tolerance absorbs
    // the quantization of the instance transforms and the per pixel depth resolution.
    const float tolerance = max(0.05f, rasterDistance * 0.01f);
    color = abs(rayDistance - rasterDistance) <= tolerance ? c_agreeColor : c_mismatchColor;
  }
  else if (rayHitGeometry)
  {
    color = c_rayOnlyColor;
  }
  else if (rasterHasGeometry)
  {
    color = c_mismatchColor;
  }

  g_rtDebug[pixel] = float4(color, rayDistance);
}

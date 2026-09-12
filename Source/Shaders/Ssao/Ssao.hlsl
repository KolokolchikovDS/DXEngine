#include "SharedRenderTypes.h"
#include "SharedConstants.h"
#include "Include/Utils.hlsli"

cbuffer ConstantBuffer : register(b0)
{
  FrameData g_frameData;
}

Texture2D g_sceneDepth : register(t0);
Texture2D<float4> g_sceneNormals : register(t1);
RWTexture2D<float> g_ssaoHistory : register(u0);

// Fixed hemisphere kernel (z-up, roughly uniform). Rotated per pixel.
// Keep the entry count in sync with SSAO_TAP_COUNT.
static const float3 c_ssaoTaps[SSAO_TAP_COUNT] = {
  float3(0.0f, 0.0f, 1.0f),
  float3(0.661f, 0.0f, 0.75f), float3(0.0f, 0.661f, 0.75f), float3(-0.661f, 0.0f, 0.75f), float3(0.0f, -0.661f, 0.75f),
  float3(0.648f, 0.648f, 0.4f), float3(-0.648f, 0.648f, 0.4f), float3(-0.648f, -0.648f, 0.4f), float3(0.648f, -0.648f, 0.4f),
  float3(0.989f, 0.0f, 0.15f), float3(-0.494f, 0.856f, 0.15f), float3(-0.494f, -0.856f, 0.15f),
};

// View-space position from a depth tap. The near/far clips live only on the CPU
// (glTF cameras override them), so depth is linearized through the projection
// elements. Indexing note: the engine uploads transposed matrices but HLSL reads
// them column-major, the two transposes cancel, so proj[i][j] addresses the SAME
// math element as C++ M[i][j]: z_view = M[3][2] / (depth - M[2][2]).
float3 reconstructViewPos(float2 uv, float depth, float4x4 proj)
{
  float viewZ = proj[3][2] / (depth - proj[2][2]);
  float2 ndc  = float2(uv.x * 2.0f - 1.0f, 1.0f - uv.y * 2.0f);
  return float3(ndc.x / proj[0][0], ndc.y / proj[1][1], 1.0f) * viewZ;
}

[numthreads(8, 8, 1)]
void CS(uint3 dtid : SV_DispatchThreadID)
{
  float2 resolution = g_frameData.resolution;
  if (dtid.x >= uint(resolution.x) || dtid.y >= uint(resolution.y))
    return;

  float2 centerUv = (float2(dtid.xy) + 0.5f) / resolution;
  float centerDepth = g_sceneDepth.Load(int3(dtid.xy, 0)).x;

  // Sky (cleared depth == 1.0) never occludes. NOTE: do not use 0.9999 here:
  // with near = 0.01 / far = 10000 the depth 0.9999 already hits at ~99 m,
  // so distant buildings would pop to white when approaching them.
  if (centerDepth >= 1.0f)
  {
    g_ssaoHistory[dtid.xy] = 1.0f;
    return;
  }

  float4x4 proj = g_frameData.renderCamera.proj;
  float3 centerPos = reconstructViewPos(centerUv, centerDepth, proj);

  float3 packedNormal = g_sceneNormals.Load(int3(dtid.xy, 0)).xyz * 2.0f - 1.0f;
  if (dot(packedNormal, packedNormal) < 1e-6f)
  {
    g_ssaoHistory[dtid.xy] = 1.0f;
    return;
  }
  float3 centerNormal = normalize(packedNormal);

  // Tangent frame around the normal; kernel rotated by a per-pixel static angle
  // (stable across frames, no temporal noise).
  float3 helper   = abs(centerNormal.z) < 0.999f ? float3(0.0f, 0.0f, 1.0f) : float3(1.0f, 0.0f, 0.0f);
  float3 tangent  = normalize(cross(helper, centerNormal));
  float3 bitangent = cross(centerNormal, tangent);
  float angle     = float(hash(dtid.y * 2048u + dtid.x)) * (6.2831853f / 4294967295.0f);
  float cosAngle  = cos(angle);
  float sinAngle  = sin(angle);

  float occlusion = 0.0f;
  float validTapCount = 0.0f;
  for (uint tapIndex = 0; tapIndex < SSAO_TAP_COUNT; ++tapIndex)
  {
    float3 tapDir = c_ssaoTaps[tapIndex];
    float2 rotatedXy = float2(
        tapDir.x * cosAngle - tapDir.y * sinAngle,
        tapDir.x * sinAngle + tapDir.y * cosAngle);
    float3 tapVec = tangent * rotatedXy.x + bitangent * rotatedXy.y + centerNormal * tapDir.z;

    // Project the world-radius offset to screen uv (viewZ from the center tap).
    // uv.y grows downwards while NDC/view Y grows upwards, so the y offset flips
    // sign (matching reconstructViewPos); a wrong flip mirrors the kernel and
    // reads the floor at nearer depth, faking self-occlusion bands.
    // The footprint is clamped; taps that leave the screen are skipped (and the
    // estimate renormalized below): border taps reading the surface itself
    // paint a band along the screen edge.
    float2 tapOffset = float2(tapVec.x * proj[0][0], -tapVec.y * proj[1][1]) * SSAO_RADIUS * 0.5f / max(centerPos.z, 1e-3f);
    float offsetLength = length(tapOffset);
    if (offsetLength > SSAO_MAX_TAP_OFFSET)
      tapOffset *= SSAO_MAX_TAP_OFFSET / offsetLength;
    float2 tapUv = centerUv + tapOffset;
    if (any(tapUv < 0.0f) || any(tapUv >= 1.0f))
      continue;

    int2 tapPixel = min(int2(tapUv * resolution), int2(resolution) - 1);
    float tapDepth = g_sceneDepth.Load(int3(tapPixel, 0)).x;
    // Sky taps carry no surface: skipping (like off-screen taps) keeps them
    // from diluting the estimate toward white around silhouettes.
    if (tapDepth >= 1.0f)
      continue;
    float3 tapPos = reconstructViewPos(tapUv, tapDepth, proj);

    // Occluded when the tap surface is closer than the center (minus bias), falling
    // off with 3D distance. The falloff is load-bearing: without it the saturate
    // above reports 1.0 for ANY nearer surface (a wall meters away counts as much
    // as contact geometry), painting a uniform veil over the whole frame.
    // NOTE: no facing test against the tap normal here. It looks more correct,
    // but on normal-mapped detail it flips randomly and halves real occlusion;
    // the depth range test below already rejects everything behind the center.
    // The center-normal cosine weight below is stable (uses only the center
    // normal): it kills grazing self-occlusion of flat surfaces while keeping
    // true contact (tap offset along the normal).
    float3 tapOffsetVec = tapPos - centerPos;
    float tapDist       = length(tapOffsetVec);
    float range         = saturate((centerPos.z - tapPos.z - SSAO_BIAS) / SSAO_RADIUS);
    float distFalloff   = saturate(1.0f - tapDist / (SSAO_RADIUS * 2.0f));
    float normalWeight  = saturate(dot(tapOffsetVec / max(tapDist, 1e-4f), centerNormal));
    occlusion += range * distFalloff * normalWeight;
    validTapCount += 1.0f;
  }

  float ao = 1.0f - SSAO_INTENSITY * pow(saturate(occlusion / max(validTapCount, 1.0f)), SSAO_POWER);
  g_ssaoHistory[dtid.xy] = saturate(ao);
}

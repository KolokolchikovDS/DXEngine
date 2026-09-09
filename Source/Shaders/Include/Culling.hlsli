#pragma once

#include "SharedRenderTypes.h"


float signedPointPlaneDistance(float3 position, float3 planeN, float3 planeP)
{
  return dot(planeN, position - planeP);
}

bool visibleFrustumPlanes(float4 sphere, FrustumData frustum)
{
  if (signedPointPlaneDistance(sphere.xyz, frustum.planes[0].normal, frustum.planes[0].position) < -sphere.w)
    return false;
  if (signedPointPlaneDistance(sphere.xyz, frustum.planes[1].normal, frustum.planes[1].position) < -sphere.w)
    return false;
  if (signedPointPlaneDistance(sphere.xyz, frustum.planes[2].normal, frustum.planes[2].position) < -sphere.w)
    return false;
  if (signedPointPlaneDistance(sphere.xyz, frustum.planes[3].normal, frustum.planes[3].position) < -sphere.w)
    return false;
  if (signedPointPlaneDistance(sphere.xyz, frustum.planes[4].normal, frustum.planes[4].position) < -sphere.w)
    return false;
  if (signedPointPlaneDistance(sphere.xyz, frustum.planes[5].normal, frustum.planes[5].position) < -sphere.w)
    return false;
  return true;
}

bool visibleFrustumSphere(float4 sphere, float4 frustumSphere)
{
  bool inside = (distance(sphere.xyz, frustumSphere.xyz) < (sphere.w + frustumSphere.w));
  return inside;
}

bool visibleFrustumCone(float4 sphere, FrustumCone cone)
{
  float3 v0 = sphere.xyz - cone.tip;
  float d0  = dot(v0, cone.direction);
  bool i0   = (d0 <= (cone.height + sphere.w));

  float cs = cos(cone.angle * 0.5);
  float sn = sin(cone.angle * 0.5);
  float axialDist    = dot(v0, cone.direction);
  float coneRadiusAt = axialDist * sn / cs;
  float radialDist   = sqrt(dot(v0, v0) - (axialDist * axialDist));
  float radialDiff   = radialDist - coneRadiusAt;
  float sideDist     = radialDiff * cs;
  bool i1  = (sideDist < sphere.w);

  return i0 && i1;
}

bool visibleFrustumConeAndNearPlane(float4 sphere, FrustumData frustum)
{
  bool i0 = visibleFrustumCone(sphere, frustum.cone);

  FrustumPlane frNear = frustum.planes[FRUSTUM_PLANE_NEAR];
  float d0            = signedPointPlaneDistance(sphere.xyz, frNear.normal, frNear.position);
  bool i1             = (abs(d0) < sphere.w); // Intersects with near plane
  bool i2             = (d0 > 0); // On positive half space of near plane

  return i0 && (i1 || i2);
}

float calcPixelRadiusClip(float4 sphereW, float4x4 viewProj, float2 resolution)
{
  float4 clipCenter = mul(float4(sphereW.xyz, 1.0f), viewProj);
  float safeW       = max(clipCenter.w, 1e-6f);
  float p11         = viewProj[1][1];
  float clipRadius  = (sphereW.w * p11) / safeW;
  return clipRadius * resolution.y * 0.5f;
}

bool visibleSubPixel(float pixelRadius, float threshold)
{
  return pixelRadius > threshold;
}

bool visibleCone(float4 sphereW, float4 coneAxisCutoff, float4x4 worldInstance, float3 cameraWorld, float pixelRadius)
{
  float3 coneAxisWorld   = normalize(mul(coneAxisCutoff.xyz, (float3x3)worldInstance));
  float3 cameraToMeshlet = sphereW.xyz - cameraWorld;
  float viewDistance     = length(cameraToMeshlet);

  float factor = saturate((pixelRadius - CONE_CULL_MIN_PIXEL_RADIUS) / CONE_CULL_PIXEL_FALLOFF_RANGE);

  // The margin keeps silhouette meshlets alive when the sphere term fades out on small radii.
  float threshold = coneAxisCutoff.w * viewDistance * factor + sphereW.w * factor + CONE_CULL_MARGIN * viewDistance;
  bool culled     = dot(cameraToMeshlet, coneAxisWorld) >= threshold;
  return !culled;
}

// 2D Polyhedral Bounds of a Clipped, Perspective-Projected 3D Sphere. Michael Mara, Morgan McGuire. 2013
bool projectSphere(float3 center, float radius, float znear, float P00, float P11, out float4 aabb)
{
  if (center.z < radius + znear)
    return false;

  float3 cr   = center * radius;
  float czr2  = center.z * center.z - radius * radius;

  float vx    = sqrt(center.x * center.x + czr2);
  float minx  = (vx * center.x - cr.z) / (vx * center.z + cr.x);
  float maxx  = (vx * center.x + cr.z) / (vx * center.z - cr.x);

  float vy    = sqrt(center.y * center.y + czr2);
  float miny  = (vy * center.y - cr.z) / (vy * center.z + cr.y);
  float maxy  = (vy * center.y + cr.z) / (vy * center.z - cr.y);

  aabb = float4(minx * P00, miny * P11, maxx * P00, maxy * P11);
  aabb = aabb.xwzy * float4(0.5f, -0.5f, 0.5f, -0.5f) + float4(0.5f, 0.5f, 0.5f, 0.5f); // clip space -> uv space

  return true;
}

float getOcclusionMip(float4 aabb, float pyramidWidth, float pyramidHeight)
{
  float2 size = aabb.zw - aabb.xy;

  float level = ceil(log2(max(size.x * pyramidWidth, size.y * pyramidHeight)));

  float2 fmipSize = float2(pyramidWidth, pyramidHeight) * exp2(1.0f - level);
  level -= float(all(frac(aabb.xy * fmipSize) + size * fmipSize <= float2(2.0f, 2.0f)));

  return max(level, 0.0f);
}

uint getHzbLevelBaseOffset(uint level, float baseWidth, float baseHeight)
{
  uint offset = 0;
  for (uint i = 0; i < level; ++i)
  {
    const uint levelWidth  = max(1u, uint(floor(baseWidth / exp2(float(i)))));
    const uint levelHeight = max(1u, uint(floor(baseHeight / exp2(float(i)))));
    offset += levelWidth * levelHeight;
  }
  return offset;
}

uint2 getHzbLevelDims(uint level, float baseWidth, float baseHeight)
{
  return uint2(
      max(1u, uint(floor(baseWidth / exp2(float(level))))),
      max(1u, uint(floor(baseHeight / exp2(float(level))))) );
}

float sampleHzbMin(StructuredBuffer<float> hzb, uint level, float2 uv, float baseWidth, float baseHeight)
{
  uint2 dims = getHzbLevelDims(level, baseWidth, baseHeight);
  float2 texel = uv * float2(dims) - 0.5f;

  int2 c0 = clamp(int2(floor(texel)), int2(0, 0), int2(dims) - 1);
  int2 c1 = min(c0 + int2(1, 1), int2(dims) - 1);

  const uint base = getHzbLevelBaseOffset(level, baseWidth, baseHeight);
  const uint row  = uint(dims.x);

  float d00 = hzb[base + c0.y * row + c0.x];
  float d10 = hzb[base + c0.y * row + c1.x];
  float d01 = hzb[base + c1.y * row + c0.x];
  float d11 = hzb[base + c1.y * row + c1.x];

  return min(min(d00, d10), min(d01, d11));
}

float sampleHzbMinUav(RWStructuredBuffer<float> hzb, uint level, float2 uv, float baseWidth, float baseHeight)
{
  uint2 dims = getHzbLevelDims(level, baseWidth, baseHeight);
  float2 texel = uv * float2(dims) - 0.5f;

  int2 c0 = clamp(int2(floor(texel)), int2(0, 0), int2(dims) - 1);
  int2 c1 = min(c0 + int2(1, 1), int2(dims) - 1);

  const uint base = getHzbLevelBaseOffset(level, baseWidth, baseHeight);
  const uint row  = uint(dims.x);

  float d00 = hzb[base + c0.y * row + c0.x];
  float d10 = hzb[base + c0.y * row + c1.x];
  float d01 = hzb[base + c1.y * row + c0.x];
  float d11 = hzb[base + c1.y * row + c1.x];

  return min(min(d00, d10), min(d01, d11));
}
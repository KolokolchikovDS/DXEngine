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

  float factor = saturate((pixelRadius - CONE_CULL_MIN_PIXEL_RADIUS) / CONE_CULL_PIXEL_FALLOFF_RANGE);

  bool culled  = dot(cameraToMeshlet, coneAxisWorld) >= coneAxisCutoff.w * length(cameraToMeshlet) * factor + sphereW.w * factor;
  return !culled;
}
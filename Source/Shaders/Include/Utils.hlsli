#pragma once


float signedPointPlaneDistance(float3 P, float3 planeN, float3 planeP)
{
  return dot(planeN, P - planeP);
};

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
};

float getMaxScale(float4x4 m)
{
  float sx = length(float3(m[0][0], m[0][1], m[0][2]));
  float sy = length(float3(m[1][0], m[1][1], m[1][2]));
  float sz = length(float3(m[2][0], m[2][1], m[2][2]));
  return max(sx, max(sy, sz));
}

bool visibleFrustumSphere(float4 sphere, float4 frustumSphere)
{
  // Intersection or inside with frustum sphere
  bool inside = (distance(sphere.xyz, frustumSphere.xyz) < (sphere.w + frustumSphere.w));
  return inside;
};

bool visibleFrustumCone(float4 sphere, FrustumCone cone)
{
  // Cone and sphere are within intersectable range
  float3 v0 = sphere.xyz - cone.tip;
  float d0  = dot(v0, cone.direction);
  bool i0   = (d0 <= (cone.height + sphere.w));

  float cs = cos(cone.angle * 0.5);
  float sn = sin(cone.angle * 0.5);
  float a  = dot(v0, cone.direction);
  float b  = a * sn / cs;
  float c  = sqrt(dot(v0, v0) - (a * a));
  float d  = c - b;
  float e  = d * cs;
  bool i1  = (e < sphere.w);

  return i0 && i1;
};

bool visibleFrustumConeAndNearPlane(float4 sphere, FrustumData frustum)
{
  bool i0 = visibleFrustumCone(sphere, frustum.cone);

  FrustumPlane frNear = frustum.planes[FRUSTUM_PLANE_NEAR];
  float d0            = signedPointPlaneDistance(sphere.xyz, frNear.normal, frNear.position);
  bool i1             = (abs(d0) < sphere.w); // Intersects with near plane
  bool i2             = (d0 > 0); // On positive half space of near plane

  return i0 && (i1 || i2);
};

uint selectLOD(
    uint lodsOffset,
    uint lodsCount,
    float dist,
    float maxScale,
    float4x4 proj,
    float2 resolution,
    StructuredBuffer<MeshLod> meshLods)
{
  if (lodsCount <= 1)
    return 0;

  const float thresholdPixels = 1.0f; // TODO: move to settings.

  float errorToPixels = (proj[1][1] * resolution.y * 0.5f) / max(dist, 1e-5f);

  uint selectedLod = 0;

  for (uint i = 1; i < lodsCount; ++i)
  {
    float spatialError = meshLods[lodsOffset + i].error * maxScale;
    float pixelError   = spatialError * errorToPixels;

    if (pixelError <= thresholdPixels)
      selectedLod = i;
    else
      break;
  }

  return selectedLod;
}

bool visibleSubPixel(float3 centerWorld, float radiusWorld, float4x4 viewProj, float2 resolution)
{
  float4 clipCenter = mul(float4(centerWorld, 1.0f), viewProj);

  if (clipCenter.w <= 0.0f)
    return true;

  float p11         = viewProj[1][1];
  float clipRadius  = (radiusWorld * p11) / clipCenter.w;
  float pixelRadius = clipRadius * resolution.y * 0.5f;
  return pixelRadius > 1.5f;
}

float calcPixelRadius(float3 centerWorld, float radiusWorld, float4x4 viewProj, float2 resolution)
{
  float4 clipCenter = mul(float4(centerWorld, 1.0f), viewProj);
  float safeW       = max(clipCenter.w, 1e-6f);
  float p11         = viewProj[1][1];
  float clipRadius  = (radiusWorld * p11) / safeW;
  return clipRadius * resolution.y * 0.5f;
}

bool visibleCone(
    MeshletBounds bounds,
    float4x4 worldInstance,
    float3 cameraWorld,
    float4x4 viewProj,
    float2 resolution)
{
  float maxScale = getMaxScale(worldInstance);

  float3 centerWorld     = mul(float4(bounds.sphere.xyz, 1.0f), worldInstance).xyz;
  float radiusWorld      = bounds.sphere.w * maxScale;
  float3 coneAxisWorld   = normalize(mul(bounds.coneAxis, (float3x3)worldInstance));
  float3 cameraToMeshlet = centerWorld - cameraWorld;

  float pixelRadius = calcPixelRadius(centerWorld, radiusWorld, viewProj, resolution);
  float factor      = saturate((pixelRadius - 6.0f) / 30.0f);

  bool culled = dot(cameraToMeshlet, coneAxisWorld) >= bounds.coneCutoff * length(cameraToMeshlet) * factor + radiusWorld * factor;

  return !culled;
}

uint hash(uint x)
{
  x ^= x >> 16;
  x *= 0x7feb352d;
  x ^= x >> 15;
  x *= 0x846ca68b;
  x ^= x >> 16;
  return x;
}

float3 debugColor(uint id)
{
  uint h = hash(id);

  return float3(
      float((h >> 0) & 255) / 255.0,
      float((h >> 8) & 255) / 255.0,
      float((h >> 16) & 255) / 255.0);
}
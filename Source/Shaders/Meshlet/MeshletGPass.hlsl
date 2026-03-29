#include <Include/CommonStructs.hlsli>

cbuffer CBFrame : register(b0)
{
  FrameData g_framePass;
};

cbuffer PushConstants : register(b1)
{
  InstancedMeshletPushConstants g_instanceConstants;
};

StructuredBuffer<InstanceData> g_instanceData : register(t0);
StructuredBuffer<MeshLOD> g_meshLods : register(t1);
StructuredBuffer<VertexPosition> g_vertexPositions : register(t2);
StructuredBuffer<VertexAttributes> g_vertexAttributes : register(t3);
StructuredBuffer<Meshlet> g_meshlets : register(t4);
StructuredBuffer<float4> g_meshletBounds : register(t5);
StructuredBuffer<uint> g_meshletVertices : register(t6);
StructuredBuffer<uint> g_meshletTriangles : register(t7);
StructuredBuffer<uint> g_meshletCones : register(t8);


struct MeshOutput
{
  float4 posH : SV_POSITION;
  float3 color : COLOR;
};

#define AS_GROUP_SIZE 32

struct Payload
{
  uint instanceIndices[AS_GROUP_SIZE];
  uint meshletIndices[AS_GROUP_SIZE];
};

groupshared Payload s_payload;

float signedPointPlaneDistance(float3 P, float3 planeN, float3 planeP)
{
  return dot(planeN, P - planeP);
};

bool visibleFrustumPlanes(float4 sphere)
{
  if (signedPointPlaneDistance(sphere.xyz, g_framePass.frustum.planes[0].normal, g_framePass.frustum.planes[0].position) < -sphere.w)
    return false;
  if (signedPointPlaneDistance(sphere.xyz, g_framePass.frustum.planes[1].normal, g_framePass.frustum.planes[1].position) < -sphere.w)
    return false;
  if (signedPointPlaneDistance(sphere.xyz, g_framePass.frustum.planes[2].normal, g_framePass.frustum.planes[2].position) < -sphere.w)
    return false;
  if (signedPointPlaneDistance(sphere.xyz, g_framePass.frustum.planes[3].normal, g_framePass.frustum.planes[3].position) < -sphere.w)
    return false;
  if (signedPointPlaneDistance(sphere.xyz, g_framePass.frustum.planes[4].normal, g_framePass.frustum.planes[4].position) < -sphere.w)
    return false;
  if (signedPointPlaneDistance(sphere.xyz, g_framePass.frustum.planes[5].normal, g_framePass.frustum.planes[5].position) < -sphere.w)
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

bool visibleFrustumSphere(float4 sphere)
{
  // Intersection or inside with frustum sphere
  bool inside = (distance(sphere.xyz, g_framePass.frustum.sphere.xyz) < (sphere.w + g_framePass.frustum.sphere.w));
  return inside;
};

bool visibleFrustumCone(float4 sphere)
{
  // Cone and sphere are within intersectable range
  float3 v0 = sphere.xyz - g_framePass.frustum.cone.tip;
  float d0  = dot(v0, g_framePass.frustum.cone.direction);
  bool i0   = (d0 <= (g_framePass.frustum.cone.height + sphere.w));

  float cs = cos(g_framePass.frustum.cone.angle * 0.5);
  float sn = sin(g_framePass.frustum.cone.angle * 0.5);
  float a  = dot(v0, g_framePass.frustum.cone.direction);
  float b  = a * sn / cs;
  float c  = sqrt(dot(v0, v0) - (a * a));
  float d  = c - b;
  float e  = d * cs;
  bool i1  = (e < sphere.w);

  return i0 && i1;
};

bool visibleFrustumConeAndNearPlane(float4 sphere)
{
  bool i0 = visibleFrustumCone(sphere);

  FrustumPlane frNear = g_framePass.frustum.planes[FRUSTUM_PLANE_NEAR];
  float d0            = signedPointPlaneDistance(sphere.xyz, frNear.normal, frNear.position);
  bool i1             = (abs(d0) < sphere.w); // Intersects with near plane
  bool i2             = (d0 > 0); // On positive half space of near plane

  return i0 && (i1 || i2);
};

uint selectLOD(float3 center, float radius, uint lodsCount)
{
  if (lodsCount <= 1)
    return 0;

  float dist        = distance(g_framePass.frustum.cone.tip, center);
  float screenRatio = radius / max(dist, 1e-5f);
  float qualityBias = 1.f; // TODO: move to settings
  float baseRatio   = 0.1f; // TODO: move to settings
  float fLod        = log2(baseRatio / (screenRatio * qualityBias));
  int iLod          = (int)max(0.0f, fLod);
  return min((uint)iLod, lodsCount - 1);
}

bool visibleSubPixel(float3 centerWorld, float radiusWorld, float4x4 viewProj, float2 resolution)
{
  float4 clipCenter = mul(float4(centerWorld, 1.0f), viewProj);

  if (clipCenter.w <= 0.0f)
    return true;

  float p11         = viewProj[1][1];
  float clipRadius  = (radiusWorld * p11) / clipCenter.w;
  float pixelRadius = clipRadius * resolution.y * 0.5f;
  return pixelRadius > 2.0f;
}

bool visibleMeshletBackface(uint packedCone, float3 centerWorld, float radiusWorld, float4x4 world)
{
  int cx   = asint(packedCone << 24) >> 24;
  int cy   = asint(packedCone << 16) >> 24;
  int cz   = asint(packedCone << 8)  >> 24;
  int ccut = asint(packedCone)       >> 24;

  float3 axisLocal = float3(cx, cy, cz) / 127.0f;
  axisLocal = -axisLocal;
  float  cutoff    = float(ccut) / 127.0f;
  
  float3 centerVS = mul(float4(centerWorld, 1.0f), g_framePass.view).xyz;
  
  float3 axisWorld = mul((float3x3)world, axisLocal);
  float3 axisVS    = normalize(mul((float3x3)g_framePass.view, axisWorld));

  float dist = length(centerVS);

  return dot(centerVS, axisVS) <= cutoff * dist + radiusWorld;
}

[numthreads(AS_GROUP_SIZE, 1, 1)]
void AS(
    uint gtid : SV_GroupThreadID,
    uint dtid : SV_DispatchThreadID,
    uint gid : SV_GroupID
    )
{
  bool visible = false;

  uint instanceIndex = dtid / g_instanceConstants.maxMeshletCount;

  uint candidateMeshletIndex       = dtid % g_instanceConstants.maxMeshletCount;
  uint selectedMeshletIndex        = 0;
  uint selectedMeshletGlobalOffset = 0;

  if (instanceIndex < g_instanceConstants.instanceCount)
  {
    uint globalInstanceIdx = g_instanceConstants.instanceOffset + instanceIndex;
    float4x4 world         = g_instanceData[globalInstanceIdx].world;

    float maxScale = getMaxScale(world);

    float4 meshCenterLocal = float4(g_instanceConstants.meshBounds.xyz, 1.0f);
    float3 meshCenterWorld = mul(meshCenterLocal, world).xyz;
    float objRadius        = g_instanceConstants.meshBounds.w * maxScale;

    uint lodIdx = selectLOD(meshCenterWorld, objRadius, g_instanceConstants.lodsCount);

    MeshLOD activeLOD = g_meshLods[g_instanceConstants.lodsOffset + lodIdx];

    if (candidateMeshletIndex < activeLOD.meshletCount)
    {
      selectedMeshletIndex = candidateMeshletIndex;

      uint globalMeshletIdx = activeLOD.meshletOffset + selectedMeshletIndex;

      float4 bounds        = g_meshletBounds[globalMeshletIdx];
      float4 centerWorld   = mul(float4(bounds.xyz, 1.0), world);
      float radiusWorld    = bounds.w * maxScale;
      float4 meshletSphere = float4(centerWorld.xyz, radiusWorld);

      visible = visibleSubPixel(centerWorld.xyz, radiusWorld, g_framePass.viewProj, g_framePass.resolution);
      visible = visible && visibleMeshletBackface(
                    g_meshletCones[globalMeshletIdx],
                    centerWorld.xyz,
                    radiusWorld,
                    world);

      visible                     = visible && visibleFrustumSphere(meshletSphere);
      visible                     = visible && visibleFrustumConeAndNearPlane(meshletSphere);
      visible                     = visible && visibleFrustumPlanes(meshletSphere);
      selectedMeshletGlobalOffset = activeLOD.meshletOffset;
    }
  }

  if (visible)
  {
    uint slotIdx                       = WavePrefixCountBits(visible);
    s_payload.instanceIndices[slotIdx] = instanceIndex;
    s_payload.meshletIndices[slotIdx]  = selectedMeshletGlobalOffset + selectedMeshletIndex;
  }

  uint visibleCount = WaveActiveCountBits(visible);
  DispatchMesh(visibleCount, 1, 1, s_payload);
}


[outputtopology("triangle")]
[numthreads(128, 1, 1)]
void MS(
    uint gtid : SV_GroupThreadID,
    uint gid : SV_GroupID,
    in payload Payload    payload,
    out indices uint3      triangles[128],
    out vertices MeshOutput vertices[64])
{
  uint localInstanceIndex  = payload.instanceIndices[gid];
  uint globalMeshletIndex  = payload.meshletIndices[gid];
  uint globalInstanceIndex = g_instanceConstants.instanceOffset + localInstanceIndex;

  Meshlet m = g_meshlets[globalMeshletIndex];

  SetMeshOutputCounts(m.vertexCount, m.triangleCount);

  if (gtid < m.triangleCount)
  {
    uint packed     = g_meshletTriangles[m.triangleOffset + gtid];
    uint vIdx0      = (packed >> 0) & 0xFF;
    uint vIdx1      = (packed >> 8) & 0xFF;
    uint vIdx2      = (packed >> 16) & 0xFF;
    triangles[gtid] = uint3(vIdx0, vIdx1, vIdx2);
  }

  if (gtid < m.vertexCount)
  {
    uint vertexIndex = m.vertexOffset + gtid;
    vertexIndex      = g_meshletVertices[vertexIndex];

    vertices[gtid].posH = mul(
        float4(g_vertexPositions[vertexIndex].x, g_vertexPositions[vertexIndex].y, g_vertexPositions[vertexIndex].z, 1.0),
        g_instanceData[globalInstanceIndex].mvp);

    float3 color = float3(
        float(globalMeshletIndex & 1),
        float(globalMeshletIndex & 3) / 4,
        float(globalMeshletIndex & 7) / 8);
    vertices[gtid].color = color;
  }
}


float4 PS(MeshOutput input) : SV_TARGET
{
  return float4(input.color, 1);
}
#pragma once

#define COMPUTE_GROUP_SIZE_X 64
#define AS_GROUP_SIZE 32

enum
{
  FRUSTUM_PLANE_LEFT = 0,
  FRUSTUM_PLANE_RIGHT = 1,
  FRUSTUM_PLANE_TOP = 2,
  FRUSTUM_PLANE_BOTTOM = 3,
  FRUSTUM_PLANE_NEAR = 4,
  FRUSTUM_PLANE_FAR = 5,
};

struct FrustumPlane
{
  float3 normal;
  float padding;
  float3 position;
  float padding1;
};

struct FrustumCone
{
  float3 tip;
  float height;
  float3 direction;
  float angle;
};

struct FrustumData
{
  FrustumPlane planes[6];
  FrustumCone cone;
  float4 sphere;
  float4 corners[8];
};

struct FrameData
{
  float4x4 view;
  float4x4 proj;
  float4x4 viewProj;
  FrustumData frustum;
  float2 resolution;
  float padding[2];
};


struct PerInstanceData
{
  int perInstanceOffset;
  float padding[2];
};

struct InstanceData
{
  float4x4 world;
  float4x4 mvp;
};

struct VertexPosition
{
  float16_t x;
  float16_t y;
  float16_t z;
  uint16_t pad;
};

struct VertexAttributes
{
  uint normal; // 10-10-10-2
  uint16_t tangent; // 8-8 octahedral
  float16_t tu;
  float16_t tv;
  uint16_t pad;
};

struct Meshlet
{
  uint vertexOffset;
  uint triangleOffset;
  uint vertexCount;
  uint triangleCount;
};

struct InstancedMeshletPushConstants
{
  uint lodsOffset;
  uint lodsCount;
  uint instanceOffset;
  uint instanceCount;
  float4 meshBounds;
  uint maxMeshletCount;
  float padding[3];
};

struct MeshLOD
{
  uint meshletOffset;
  uint meshletCount;
  float error;
};

struct BatchInputData
{
  uint instanceOffset;
  uint instanceCount;
  uint lodsOffset;
  uint lodsCount;
  float4 meshBounds;
  uint maxMeshletCount;
};

struct DispatchIndirectArgs
{
  uint ThreadGroupCountX;
  uint ThreadGroupCountY;
  uint ThreadGroupCountZ;
};

// Output of the cull compute pass — one per visible instance
struct VisibleInstance
{
  uint instanceIndex;   // local index within batch
  uint meshletOffset;   // global meshlet offset for the selected LOD
  uint meshletCount;    // meshlet count for the selected LOD
};
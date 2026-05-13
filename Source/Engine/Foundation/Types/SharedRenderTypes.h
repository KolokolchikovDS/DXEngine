#pragma once

#ifdef __cplusplus
#include "Math/Vector.h"
#include "Math/Matrix.h"
#include <cstdint>
#define FLOAT2 math::CVector<float, 2>
#define FLOAT3 math::CVector<float, 3>
#define FLOAT4 math::CVector<float, 4>
#define FLOAT4X4 math::CMatrix
#define UINT32 std::uint32_t
#define UINT16 std::uint16_t
#define FLOAT16 std::uint16_t
#define ALIGNAS16 alignas(16)
#else
#define FLOAT2 float2
#define FLOAT3 float3
#define FLOAT4 float4
#define FLOAT4X4 float4x4
#define UINT32 uint
#define UINT16 uint16_t
#define FLOAT16 float16_t
#define ALIGNAS16
#endif


#define COMPUTE_GROUP_SIZE_X 64
#define AS_GROUP_SIZE 32
#define MAX_MS_DISPATCH_DIM 65535
#define MS_GROUP_X 256

#define MAX_INSTANCES (1 << 22)
#define MAX_VISIBLE_INSTANCES (1 << 20)
#define MAX_VISIBLE_MESHLETS (1 << 24)

#define FRAME_COUNTERS_BUFFER_SIZE 1024
#define VISIBLE_INSTANCES_COUNTER_OFFSET 0
#define MESHLET_CANDIDATE_COUNTER_OFFSET 4
#define VISIBLE_MESHLETS_COUNTER_OFFSET 8

struct DebugLineRenderItem
{
  FLOAT3 start;
  float thickness;
  FLOAT3 end;
  UINT32 color;
};

struct DebugLines
{
  UINT32 linesCount;
  float padding[3];
};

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
  FLOAT3 normal;
  float padding;
  FLOAT3 position;
  float padding1;
};

struct FrustumCone
{
  FLOAT3 tip;
  float height;
  FLOAT3 direction;
  float angle;
};

struct FrustumData
{
  FrustumPlane planes[6];
  FrustumCone cone;
  FLOAT4 sphere;
  FLOAT4 corners[8];
};

struct FrameData
{
  FLOAT4X4 view;
  FLOAT4X4 proj;
  FLOAT4X4 viewProj;
  FrustumData frustum;
};

struct MonitorData
{
  FLOAT2 resolution;
  float padding[2];
};

struct PerInstanceData
{
  int perInstanceOffset;
  float padding[3];
};

struct InstanceData
{
  FLOAT4X4 world;
  FLOAT4X4 mvp;
  UINT32 batchIndex;
  float padding[3];
};

struct RawVertex
{
  FLOAT16 x;
  FLOAT16 y;
  FLOAT16 z;
  UINT16 tangent; // 8-8 octahedral
  UINT32 normal; // 10-10-10-2
  FLOAT16 tu;
  FLOAT16 tv;
};

struct VertexPos
{
  FLOAT16 x;
  FLOAT16 y;
  FLOAT16 z;
  UINT16 padd;
};

struct VertexAttr
{
  UINT32 normal; // 10-10-10-2
  FLOAT16 tu;
  FLOAT16 tv;
  UINT16 tangent; // 8-8 octahedral
  UINT16 padd;
  float padding[2];
};

struct Meshlet
{
  UINT32 vertexOffset;
  UINT32 triangleOffset;
  UINT32 vertexCount;
  UINT32 triangleCount;
};

struct InstancedBatchPayload
{
  UINT32 lodsOffset;
  UINT32 lodsCount;
  UINT32 instanceOffset;
  UINT32 instanceCount;
  FLOAT4 meshBounds;
  UINT32 maxMeshletCount;
  float padding[3];
};

struct MeshLod
{
  UINT32 meshletOffset;
  UINT32 meshletCount;
  float error;
  float padding;
};

struct MeshletBounds
{
  FLOAT4 sphere;
  FLOAT3 coneAxis;
  float coneCutoff;
};

struct DispatchIndirectArgs
{
  UINT32 threadGroupCountX;
  UINT32 threadGroupCountY;
  UINT32 threadGroupCountZ;
};

struct MeshletCandidate
{
  UINT32 globalInstanceIdx;
  UINT32 globalMeshletIdx;
  UINT32 vertexOffset;
  UINT32 triangleOffset;
  UINT32 packedCounts;
};

struct MeshletRenderItem
{
  UINT32 globalInstanceIdx;
  UINT32 vertexOffset;
  UINT32 triangleOffset;
  UINT32 packedCounts;
};
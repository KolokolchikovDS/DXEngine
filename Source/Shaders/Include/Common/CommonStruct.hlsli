

struct FrameData
{
  float4x4 view;
  float4x4 proj;
  float4x4 viewProj;
};


struct PerInstanceData
{
  int perInstanceOffset;
  float padding[2];
};

struct InstanceData
{
  float4x4 worldMatrix;
};

struct Vertex
{
  float3 posL : POSITION;
  float3 normL : NORMAL;
  float3 tangentL : TANGENT;
  float2 texC : TEXCOORD;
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
  uint meshletOffset;
  uint meshletCount;
  uint instanceOffset;
  uint instanceCount;
};
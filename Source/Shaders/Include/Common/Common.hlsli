
struct FrameData
{
  float4x4 view;
  float4x4 proj;
  float4x4 viewProj;
};


struct PerInstanceData
{
  int colorId;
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

struct SMeshletPushConstants
{
  uint instanceOffset;
  uint verticesOffset;
  uint meshletOffset;
  uint meshletVerticesOffset;
  uint meshletTrianglesOffset;
  float3 padding;
};
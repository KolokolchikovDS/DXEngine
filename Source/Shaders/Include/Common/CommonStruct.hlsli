

struct FrustumPlane
 {
   float3 normal;
   float padding;
   float3 position;
   float padding1;
 };

struct  FrustumCone
{
  float3 tip;
  float height;
  float3 direction;
  float angle;
};

struct  FrustumData
{
  FrustumPlane planes[6];
  FrustumCone cone;
  float4 sphere;
};

struct FrameData
{
  float4x4 view;
  float4x4 proj;
  float4x4 viewProj;
  FrustumData frustum;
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
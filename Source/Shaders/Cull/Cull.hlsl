#include <Include/Common.hlsli>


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


[NumThreads(COMPUTE_GROUP_SIZE_X, 1, 1)]
void CS( )
{
  
}
#include <Include/CommonStructs.hlsli>

#define GROUP_SIZE 64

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


[NumThreads(GROUP_SIZE, 1, 1)]
void CS( )
{
}
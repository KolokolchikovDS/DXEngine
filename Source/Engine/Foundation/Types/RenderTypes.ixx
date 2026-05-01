module;
#include <Types/SharedRenderTypes.h>
export module Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.InstanceId;
import Engine.Foundation.Math;


export namespace core
{
  struct alignas(16) SGpuInstanceData
  {
    Matrix world;
    Matrix mvp;
  };

  struct SWindowDimensions
  {
    int32 width;
    int32 height;
  };
  
  struct SPipelineStatistics
  {
    uint64 IAVertices{};
    uint64 IAPrimitives{};
    uint64 VSInvocations{};
    uint64 CInvocations{};
    uint64 CPrimitives{};
    uint64 PSInvocations{};
    uint64 CSInvocations{};
    uint64 ASInvocations{};
    uint64 MSInvocations{};
    uint64 MSPrimitives{};
  };

  struct MeshData
  {
    using VertexType = Vertex;
    using IndexType  = uint32;

    FVector<VertexType> vertices;
    FVector<IndexType> indices;
  };
  
  struct MeshletGeometry
  {
    FVector<Vertex> vertexes;
    FVector<Meshlet> meshlets;
    FVector<Vec4> meshletSpheres;
    FVector<uint32> meshletCones; 
    FVector<uint32> meshletVertexIndices;
    FVector<uint32> meshletTriangleIndices;
    FVector<MeshLod> lods;
    Vec4 meshBounds;
  };
}
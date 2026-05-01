module;
#include <Types/SharedRenderTypes.h>
export module Engine.Foundation.MeshTypes;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;

export namespace core
{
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
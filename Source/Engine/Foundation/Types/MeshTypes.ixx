module;
#include <Types/SharedRenderTypes.h>
export module Engine.Foundation.MeshTypes;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;

export namespace core
{
  struct StandardMeshData
  {
    using VertexType = Vertex;
    using IndexType  = uint32;

    FVector<VertexType> vertices;
    FVector<IndexType> indices;
  };

  struct Meshlet
  {
    uint32 vertexOffset{};
    uint32 triangleOffset{};
    uint32 vertexCount{};
    uint32 triangleCount{};
  };

  struct MeshLod
  {
    uint32 meshletOffset;
    uint32 meshletCount;
    float error;
  };

  struct BoundingSphere
  {
    Vec3 center;
    float radius;

    bool operator==(const BoundingSphere& rhs) const noexcept = default;
  };

  struct MeshletCone
  {
    uint32 cone; // packed cone
  };

  struct MeshletGeometry
  {
    // Vertex Data
    FVector<Vertex> vertexes;

    // Meshlets Data
    FVector<Meshlet> meshlets;
    FVector<BoundingSphere> meshletSpheres;
    FVector<MeshletCone> meshletCones;
    FVector<uint32> meshletVertexIndices;
    FVector<uint32> meshletTriangleIndices;

    FVector<MeshLod> lods;
    BoundingSphere meshBounds;
  };

  struct BatchInputData
  {
    uint32 instanceOffset;
    uint32 instanceCount;
    uint32 lodsOffset;
    uint32 lodsCount;
    Vec4 meshBounds;
    uint32 maxMeshletCount;
  };

  struct DispatchIndirectArgs
  {
    uint32 ThreadGroupCountX;
    uint32 ThreadGroupCountY;
    uint32 ThreadGroupCountZ;
  };
}
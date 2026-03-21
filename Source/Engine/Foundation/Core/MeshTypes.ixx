export module Engine.Foundation.MeshTypes;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;

export namespace core
{
  struct VertexPosition
  {
    uint16 x{};
    uint16 y{};
    uint16 z{};
  };

  struct VertexAttributes
  {
    uint32 normal{}; // packed normal: 10-10-10-2 vector + bitangent sign
    uint16 tangent{}; // packed tangent: 8-8 octahedral
    uint16 texCoordU{};
    uint16 texCoordV{};
  };

  struct Vertex
  {
    VertexPosition position;
    VertexAttributes attributes;
  };

  struct SplitMeshData
  {
    using PositionType  = VertexPosition;
    using AttributeType = VertexAttributes;
    using IndexType     = uint32;

    FVector<PositionType> vPos;
    FVector<AttributeType> vInfo;
    FVector<IndexType> indices;
  };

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
    uint32 padding;
  };

  struct BoundingSphere
  {
    Vec4 data; // bounding sphere x,y,z - center, w - radius

    bool operator==(const BoundingSphere& rhs) const noexcept = default;
  };

  struct MeshletGeometry
  {
    // Vertex Data
    FVector<VertexPosition> vertexPositions;
    FVector<VertexAttributes> vertexAttributes;

    // Meshlets Data
    FVector<Meshlet> meshlets;
    FVector<BoundingSphere> meshletBounds;
    FVector<uint32> meshletVertexIndices;
    FVector<uint32> meshletTriangleIndices;
    
    FVector<MeshLod> lods;
    BoundingSphere meshBounds;
  };

  struct MeshletRenderItem
  {
    uint32 lodsOffset{};
    uint32 lodsCount{};
    uint32 maxMeshletCount{};
    BoundingSphere meshBounds;

    bool operator==(const MeshletRenderItem& rhs) const noexcept = default;
  };
}
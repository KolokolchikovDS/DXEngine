export module Engine.Foundation.MeshletTypes;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;

export namespace core
{
  struct VertexPos
  {
    uint16 x{};
    uint16 y{};
    uint16 z{};
    uint16 pad;
  };

  struct VertexInfo
  {
    uint32 np{}; // packed normal: 10-10-10-2 vector + bitangent sign
    uint16 tp{}; // packed tangent: 8-8 octahedral
    uint16 tu{};
    uint16 tv{};
    uint16 pad;
  };
  
  struct MeshRawData
  {
    using VertexPosType = VertexPos;
    using VertexInfoType = VertexInfo;
    using IndexType = uint32;
    
    FVector<VertexPosType> vPos;
    FVector<VertexInfoType> vInfo;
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

  struct SBoundingSphere
  {
    Vec4 sphere; // bounding sphere x,y,z - center, w - radius

    bool operator==(const SBoundingSphere& rhs) const noexcept = default;
  };

  struct MeshletGeometry
  {
    FVector<MeshRawData::VertexPosType> vPositions;
    FVector<MeshRawData::VertexInfoType> vInfo;
    FVector<Meshlet> meshlets;
    FVector<SBoundingSphere> meshletBounds;
    FVector<uint32> meshletVertices;
    FVector<uint32> meshletTriangles;
    FVector<MeshLod> lods;
    SBoundingSphere meshBounds;
  };
  
  struct SMeshletRenderItem
  {
    uint32 lodsOffset{};
    uint32 lodsCount{};
    uint32 maxMeshletCount{};
    SBoundingSphere meshBounds;

    bool operator==(const SMeshletRenderItem& rhs) const noexcept = default;
  };
  
}
export module Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.InstanceId;
import Engine.Foundation.Math;

import <tuple>;

export namespace core
{
  struct SVertex
  {
    SVertex() = default;

    constexpr SVertex(const Vec3& p, const Vec3& n, const Vec3& t, const Vec2& uv)
      : pos(p),
        normal(n),
        tangent(t),
        texUV(uv)
    {
    }

    constexpr SVertex(float px, float py, float pz, float nx, float ny, float nz, float tx, float ty, float tz, float u, float v)
      : pos(px, py, pz),
        normal(nx, ny, nz),
        tangent(tx, ty, tz),
        texUV(u, v)
    {
    }

    using PosType      = Vec3; // TODO: replace to half float.
    using NormalType   = Vec3; // TODO: replace to half float.
    using TangentType  = Vec3; // TODO: replace to half float.
    using TexCoordType = Vec2;

    PosType pos;
    NormalType normal;
    TangentType tangent;
    TexCoordType texUV;
  };


  struct SMeshRawData
  {
    using VertexType = SVertex;
    using IndexType  = uint32;

    FVector<VertexType> vertices;
    FVector<IndexType> indices;
  };

  enum class EPrimitiveType : uint8
  {
    Box,
    Sphere,
    Geosphere,
    Cylinder,
    Grid
  };

  enum class EVertexAttribute
  {
    Position,
    Normal,
    Tangent,
    TexCoord,
  };

  enum class EAlphaMode
  {
    Opaque,
    AlphaTested,
    Transparent
  };

  struct SMeshDrawingInfo
  {
    int32 vertexStart = -1;
    int32 indexStart  = -1;
    int32 indexCount  = -1;

    bool operator ==(const SMeshDrawingInfo& rhs) const noexcept
    {
      return std::tie(vertexStart, indexStart, indexCount) == std::tie(rhs.vertexStart, rhs.indexStart, rhs.indexCount);
    }
  };

  struct SMeshRenderData
  {
    SMeshDrawingInfo drawingInfo;
    bool isInitialize    = false;
    bool isVisible       = true;
    EAlphaMode alphaMode = EAlphaMode::Opaque;
    CInstanceId instanceId;
  };

  struct SCpuInstanceData
  {
    CInstanceId instanceId;
    Matrix worldMatrix;
  };

  struct SGpuInstanceData
  {
    Matrix worldMatrix;
  };

  struct SWindowDimensions
  {
    int32 width;
    int32 height;
  };

  class CGpuMesh
  {
  public:
    explicit CGpuMesh() = default;

    void setVertexDrawingInfo(uint32 vertexStart)
    {
      m_renderItem.vertexStart = vertexStart;
    }

    void setIndexDrawingInfo(uint32 indexStart, uint32 indexCount)
    {
      m_renderItem.indexStart = indexStart;
      m_renderItem.indexCount = indexCount;
    }

    const core::SMeshDrawingInfo& renderItem() const noexcept { return m_renderItem; }

    bool isInitialized() const
    {
      return m_renderItem.indexCount > 0;
    }

  private:
    SMeshDrawingInfo m_renderItem;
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

  struct SMeshlet
  {
    uint32 vertexOffset{};
    uint32 triangleOffset{};
    uint32 vertexCount{};
    uint32 triangleCount{};
  };

  struct SMeshLOD
  {
    uint32 meshletOffset;
    uint32 meshletCount;
    float error;
    uint32 padding;
  };

  struct SBoundingSphere
  {
    Vec4 sphere;  // bounding sphere x,y,z - center, w - radius
  };
  
  struct SMeshletGeometry
  {
    FVector<SVertex> vertices;
    FVector<SMeshlet> meshlets;
    FVector<SBoundingSphere> meshletBounds; 
    FVector<uint32> meshletVertices;
    FVector<uint32> meshletTriangles;
    FVector<SMeshLOD> lods;
    SBoundingSphere meshBounds;
  };

  struct SMeshletRenderItem
  {
    uint32 lodsOffset;     
    uint32 lodsCount;      
    uint32 maxMeshletCount;
    SBoundingSphere meshBounds;
  };


  struct SDebugPrimitiveRenderItem
  {
    
  };
}
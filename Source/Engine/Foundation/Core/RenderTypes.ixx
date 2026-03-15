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

    const SMeshDrawingInfo& renderItem() const noexcept { return m_renderItem; }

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
    Vec4 sphere; // bounding sphere x,y,z - center, w - radius

    bool operator==(const SBoundingSphere& rhs) const noexcept = default;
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
    uint32 lodsOffset{};
    uint32 lodsCount{};
    uint32 maxMeshletCount{};
    SBoundingSphere meshBounds;

    bool operator==(const SMeshletRenderItem& rhs) const noexcept = default;
  };


  struct SDebugPrimitiveRenderItem
  {
  };

  enum
  {
    FRUSTUM_PLANE_LEFT = 0,
    FRUSTUM_PLANE_RIGHT = 1,
    FRUSTUM_PLANE_TOP = 2,
    FRUSTUM_PLANE_BOTTOM = 3,
    FRUSTUM_PLANE_NEAR = 4,
    FRUSTUM_PLANE_FAR = 5,
  };

  struct alignas(16) SFrustumPlane
  {
    Vec3 normal{};
    float padding;
    Vec3 position{};
    float padding1;
  };

  struct alignas(16) SFrustumCone
  {
    Vec3 tip{};
    float height{};
    Vec3 direction{};
    float angle{};
  };

  struct alignas(16) SFrustumData
  {
    SFrustumPlane planes[6]{};
    SFrustumCone cone{};
    Vec4 sphere{};
  };

  struct alignas(16) SCpuFrameConstants
  {
    Matrix view{};
    Matrix proj{};
    Matrix viewProj{};
    SFrustumData frustum{};
  };
}
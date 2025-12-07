export module Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.InstanceId;
import Engine.Foundation.Math;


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

    using PosType      = Vec3;
    using NormalType   = Vec3; // TODO: replace to half float
    using TangentType  = Vec3; // TODO: replace to half float
    using TexCoordType = Vec2;

    PosType pos;
    NormalType normal;
    TangentType tangent;
    TexCoordType texUV;
  };


  struct SMeshRawData
  {
    using VertexType = SVertex;
    using IndexType  = int32;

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

  struct SRenderItem
  {
    uint32 vertexStart = 0;
    uint32 indexStart  = 0;
    uint32 indexCount  = 0;
    uint32 instanceId  = 0;
    uint32 sortKey     = 0;
  };
  
  struct SMeshRenderData
  {
    SRenderItem renderItem;
    bool isInitialize = false;
    bool isVisible       = true;
    EAlphaMode alphaMode = EAlphaMode::Opaque;
    int32 instanceId = -1;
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

}
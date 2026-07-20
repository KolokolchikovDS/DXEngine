module;
#include <Shared/SharedRenderTypes.h>
export module Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.InstanceId;
import Engine.Foundation.Math;
import Engine.Foundation.GpuMeshId;
import Engine.Foundation.TextTypes;
import Engine.Foundation.Blob;

export namespace core
{
  struct WindowDimensions
  {
    int32 width;
    int32 height;
  };

  struct PipelineStatistics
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
  
  struct RawMeshData
  {
    using VertexType = RawVertex;
    using IndexType  = uint32;

    FVector<RawVertex> vertices;
    FVector<IndexType> indices;
    int32 materialIndex{-1};
  };
  
  struct MeshletGeometry
  {
    FVector<VertexPosition> vertexPos;
    FVector<VertexAttribute> vertexAttrs;
    FVector<Meshlet> meshlets;
    FVector<MeshletBounds> meshletBounds;
    FVector<uint32> meshletTriangleIndices;
    FVector<MeshLod> lods;
    Vec4 meshBounds;
  };
  
  enum class EImageEncoding : uint8
  {
    Unknown,
    PNG,
    JPEG,
    KTX2,  
    DDS
  };
  
  struct RawTextureData
  {
    FVector<std::byte> encodedBytes;   
    EImageEncoding encoding{EImageEncoding::Unknown};
    FString        debugName;    
  };
  
  struct TextureSlot
  {
    int32  imageIndex{-1};   
    uint32 uvChannel{0};     
  };

  struct RawMaterialData
  {
    TextureSlot baseColor;
    TextureSlot metallicRoughness;
    TextureSlot normal;
    TextureSlot occlusion;
    TextureSlot emissive;

    Vec4  baseColorFactor{1.0f, 1.0f, 1.0f, 1.0f};
    float metallicFactor{1.0f};
    float roughnessFactor{1.0f};
    Vec4  emissiveFactor{0.0f, 0.0f, 0.0f, 0.0f};

    FString debugName;
  };
  
  struct RawSceneData
  {
    FVector<RawMeshData>     meshes;  
    FVector<RawMaterialData> materials;
    FVector<RawTextureData>  images;
  };

  struct RenderBatch
  {
    CGpuMeshId  meshId; 
    uint32 firstInstance;  
    uint32 instanceCount;
  };

  struct SceneRenderInfo
  {
    const CameraData& camera;
    const FVector<InstanceData>& instanceData;
    const FVector<RenderBatch>& batches;
    const FVector<CharacterRenderPayload>& characters;
    const FVector<DebugLineRenderItem>& debugLines;
  };
  
}
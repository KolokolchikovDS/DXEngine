module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Core.Types;

import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.MeshTypes;
import Engine.Foundation.Render.Batch;


export namespace gfx
{
  struct  MeshRenderItem
  {
    uint32 lodBufferOffset{};
    uint32 lodsCount{};
    uint32 lod0MeshletsCount{};
    core::BoundingSphere meshBounds;

    bool operator==(const MeshRenderItem& rhs) const noexcept = default;
  };
  
  struct SRenderResources
  {
    nvrhi::IFramebuffer* pFrameBuffer         = nullptr;
    nvrhi::BufferHandle vertexBuffer          = nullptr;
    nvrhi::BufferHandle indexBuffer           = nullptr;
    nvrhi::BufferHandle instanceDataBuffer    = nullptr;
    nvrhi::BufferHandle instanceIndexesBuffer = nullptr;
    nvrhi::BufferHandle debugLineRenderQueue  = nullptr;
  };
  
  struct alignas(256) SGpuFrameConstants
  {
    Matrix view;
    Matrix proj;
    Matrix viewProj;
    core::SFrustumData frustum;
    Vec2 resolution;
    float padding [2]; 
  };
  
  struct SScreenSpaceTextContext
  {
    Vec2 bounds;
    int32 glyphCount{};
  };

  struct SRenderFrameContext
  {
    core::SCpuFrameConstants frameConstants;
    FVector<core::RenderBatch> batches;
    SScreenSpaceTextContext text;
  };

  struct SPushConstants
  {
    int32 colorIndex{};
    int32 perInstanceOffset{};
    float padding[2];
  };

  struct SInstancedMeshletPushConstants
  {
    uint32 lodsOffset;
    uint32 lodsCount;
    uint32 instanceOffset;
    uint32 instanceCount;
    Vec4 meshBounds;
    uint32 maxMeshletCount;
    float padding[3];
  };
  
  struct alignas(16) SDebugLines
  {
    uint32 linesCount{};
    float padding[3];
  };

  struct alignas(16) VisibleInstance
  {
    uint32 instanceIndex;
    uint32 meshletOffset;
    uint32 meshletCount;
  };
  
  constexpr int32 c_computeGroupSizeX = 64;
}
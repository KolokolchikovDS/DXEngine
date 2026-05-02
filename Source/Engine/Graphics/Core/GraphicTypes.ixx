module;
#include <nvrhi/nvrhi.h>
#include <Types/SharedRenderTypes.h>
export module Engine.Graphics.Core.Types;

import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Render.Batch;


export namespace gfx
{
  struct MeshRenderItem
  {
    uint32 lodBufferOffset{};
    uint32 lodsCount{};
    uint32 lod0MeshletsCount{};
    Vec4 meshBounds;

    bool operator==(const MeshRenderItem& rhs) const noexcept = default;
  };

  struct RenderResources
  {
    nvrhi::IFramebuffer* pFrameBuffer        = nullptr;
    nvrhi::BufferHandle instanceDataBuffer   = nullptr;
    nvrhi::BufferHandle frameDataBuffer      = nullptr;
    nvrhi::BufferHandle monitorDataBuffer    = nullptr;
    nvrhi::BufferHandle debugLineRenderQueue = nullptr;
  };

  struct ScreenSpaceTextContext
  {
    Vec2 bounds;
    int32 glyphCount{};
  };

  struct RenderFrameContext
  {
    FVector<core::RenderBatch> batches;
    ScreenSpaceTextContext text;
  };

  struct InstancedMeshletPushConstants
  {
    uint32 lodsOffset;
    uint32 lodsCount;
    uint32 instanceOffset;
    uint32 instanceCount;
    Vec4 meshBounds;
    uint32 maxMeshletCount;
    float padding[3];
  };
}
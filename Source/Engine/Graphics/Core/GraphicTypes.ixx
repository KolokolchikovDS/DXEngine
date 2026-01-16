module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Core.Types;

import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;


export namespace gfx
{
  struct SRenderBatch
  {
    core::SMeshDrawingInfo meshRenderItem;
    core::SMeshletRenderItem meshletRenderItem;
    uint32 instanceOffset = 0;
    uint32 instanceCount  = 0;
  };

  struct SRenderResources
  {
    nvrhi::IFramebuffer* pFrameBuffer         = nullptr;
    nvrhi::BufferHandle vertexBuffer          = nullptr;
    nvrhi::BufferHandle indexBuffer           = nullptr;
    nvrhi::BufferHandle instanceDataBuffer    = nullptr;
    nvrhi::BufferHandle instanceIndexesBuffer = nullptr;
  };

  struct alignas(256) SGpuFrameConstants
  {
    Matrix view;
    Matrix proj;
    Matrix viewProj;
  };

  struct SCpuFrameConstants
  {
    Matrix view;
    Matrix proj;
    Matrix viewProj;
  };

  struct SScreenSpaceTextContext
  {
    Vec2 bounds;
    int32 glyphCount{};
  };

  struct SRenderFrameContext
  {
    SCpuFrameConstants frameConstants;
    FVector<SRenderBatch> batches;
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
    uint32 meshletOffset{};
    uint32 meshletCount{};
    uint32 instanceOffset{};
    uint32 instanceCount{};
  };
}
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
    SRenderBatch(core::SMeshDrawingInfo inf, const core::SMeshletRenderItem& meshletRI, uint32 first, uint32 num)
      : info{inf},
        meshletRenderItem{meshletRI},
        firstInstance{first},
        numInstances{num}
    {
    }

    core::SMeshDrawingInfo info;
    core::SMeshletRenderItem meshletRenderItem;
    uint32 firstInstance = 0;
    uint32 numInstances  = 0;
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
    int32 glyphCount = 0;
  };

  struct SRenderFrameContext
  {
    SCpuFrameConstants frameConstants;
    FVector<SRenderBatch> batches;
    SScreenSpaceTextContext text;
  };

  struct SPushConstants
  {
    int32 colorIndex        = 0;
    int32 perInstanceOffset = 0;
    float padding[2];
  };

  struct SMeshletPushConstants
  {
    uint32 instanceOffset;
    uint32 verticesOffset;
    uint32 meshletOffset;
    uint32 meshletVerticesOffset;
    uint32 meshletTrianglesOffset;
    float padding[3];
  };
}
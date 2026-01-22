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
    nvrhi::BufferHandle debugLineRenderQueue  = nullptr;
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

  struct alignas(256) SGpuFrameConstants
  {
    Matrix view;
    Matrix proj;
    Matrix viewProj;
    SFrustumData frustum;
  };

  struct SCpuFrameConstants
  {
    Matrix view{};
    Matrix proj{};
    Matrix viewProj{};
    SFrustumData frustum{};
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
    uint32 lodsOffset;
    uint32 lodsCount;
    uint32 instanceOffset;
    uint32 instanceCount;
    Vec4 meshBounds;
    uint32 maxMeshletCount;
    float padding[3];
  };

  struct alignas(16) SDebugLineRenderItem
  {
    Vec3 start;
    float thickness;
    Vec3 end;
    uint32 color;
  };

  struct alignas(16) SDebugLines
  {
    uint32 linesCount{};
    float padding[3];
  };
}
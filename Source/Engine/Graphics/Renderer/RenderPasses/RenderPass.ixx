module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RenderPass;

import <functional>;


export namespace gfx
{
  enum class ERenderPassInstance
  {
    InstanceCullCompute,
    MeshletCullCompute,
    MeshletGeo,

    ScreenSpaceText,
    ScreenSpaceComposite,

    DebugDraw,
  };

  
  
  class CComputeRenderPass
  {
  public:
    nvrhi::ComputeState getComputeState()
    {
    }

  private:
    nvrhi::ComputeState m_computeState{};
  };

  class CGraphicRenderPass
  {
  public:
    nvrhi::GraphicsState getGraphicsState()
    {
    }

  private:
    nvrhi::GraphicsState m_graphicsState{};
  };

  class CMeshletRenderPass
  {
  public:
    nvrhi::MeshletState getMeshletState()
    {
    }

  private:
    nvrhi::MeshletState m_meshletState{};
  };
}
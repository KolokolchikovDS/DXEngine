module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RenderPass;

import <functional>;


namespace gfx
{
  class CRenderPass
  {
  public:

    nvrhi::ComputeState getComputeState()
    {
      
    }

    nvrhi::MeshletState getMeshletState()
    {
      
    }

    nvrhi::GraphicsState getGraphicsState()
    {
      
    }
    

  private:
    nvrhi::ComputeState m_computeState;
    nvrhi::MeshletState m_meshletState;
    nvrhi::GraphicsState m_graphicsState;
  };
}
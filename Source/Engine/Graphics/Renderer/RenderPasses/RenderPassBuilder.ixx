module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RenderPassBuilder;

import Engine.Graphics.RenderResourceManager;





export namespace gfx
{
  
  class CRenderPassBuilder
  {
  public:
    CRenderPassBuilder(nvrhi::DeviceHandle device, const CRenderResourceManager& resourceManager)
      : m_device(device),
        m_resourceManager(resourceManager)
    {
    }

    

  private:
    nvrhi::DeviceHandle m_device;
    const CRenderResourceManager& m_resourceManager;
  };
}
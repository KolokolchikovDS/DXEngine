module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RenderPassBuilder;
import :Utils;

import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.RenderPass;
import Engine.Graphics.RenderPassDescription;


namespace gfx
{
  
  export class CRenderPassBuilder
  {
  public:
    CRenderPassBuilder(nvrhi::DeviceHandle device, const CRenderResourceManager& resourceManager)
      : m_device(device),
        m_resourceManager(resourceManager)
    {
    }

    CComputeRenderPass buildComputeRenderPass(const CRenderPassDescriptor& desc)
    {
      auto bindingLayout = createBindingLayout(m_device, m_resourceManager, desc, nvrhi::ShaderType::Compute);
      auto bindingSet = createBindingSet(m_device, m_resourceManager, bindingLayout, desc);
      auto pipeline = createComputePipeline(m_device, bindingLayout, "InstanceCull");
    }

  private:
    nvrhi::DeviceHandle m_device;
    const CRenderResourceManager& m_resourceManager;
  };
}
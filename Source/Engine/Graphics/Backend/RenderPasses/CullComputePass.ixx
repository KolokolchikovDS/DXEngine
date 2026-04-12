module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Backend.CullPass;

import Engine.Graphics.Core.Types;
import Engine.Graphics.Resources.Buffers.Manager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;

namespace gfx
{
  export class CCullComputePass
  {
  public:
    bool init(nvrhi::IDevice*, const CGpuBuffersManager&);
    void execute(nvrhi::CommandListHandle, const SRenderResources&, const SRenderFrameContext&);

  private:
    bool createShaders();
    bool createBindingLayout();
    bool createPipeline();
    bool createFrameConstantBuffer();

    nvrhi::DeviceHandle m_device;
    const CGpuBuffersManager* m_buffersManager = nullptr;
    nvrhi::ShaderHandle m_computeShader;
    nvrhi::ComputePipelineHandle m_pipeline;
    nvrhi::BindingLayoutHandle m_bindingLayout;
    nvrhi::BufferHandle m_frameConstantBuffer;
    
  };
}
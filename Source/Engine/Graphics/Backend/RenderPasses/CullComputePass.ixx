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

     nvrhi::IBuffer* visibleInstancesBuffer() const { return m_visibleInstancesBuffer; }
     nvrhi::IBuffer* indirectArgsBuffer() const { return m_indirectArgsBuffer; }
    
  private:
    bool createShaders();
    bool createBindingLayout();
    bool createPipeline();
    bool createFrameConstantBuffer();
    bool createOutputBuffers();

    nvrhi::DeviceHandle m_device;
    const CGpuBuffersManager* m_buffersManager = nullptr;
    nvrhi::ShaderHandle m_computeShader;
    nvrhi::ComputePipelineHandle m_pipeline;
    nvrhi::BindingLayoutHandle m_bindingLayout;
    nvrhi::BufferHandle m_frameConstantBuffer;

    nvrhi::BufferHandle m_visibleInstancesBuffer;
    nvrhi::BufferHandle m_indirectArgsBuffer;
    
    static constexpr  uint32 c_maxVisibleInstances = 256'000;
  };
}
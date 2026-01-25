module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Backend.DebugDrawPass;

import Engine.Graphics.Core.Types;
import Engine.Graphics.Resources.Buffers.Manager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;

namespace gfx
{
  export class CDebugDrawPass
  {
  public:
    bool init(nvrhi::IDevice*, const nvrhi::FramebufferInfo&, const CGpuBuffersManager&);
    void resize();
    void execute(nvrhi::CommandListHandle, const SRenderResources&, const SRenderFrameContext&, uint32);

  private:
    bool createShaders();
    bool createBindingLayout();
    bool createPipeline(const nvrhi::FramebufferInfo&);
    bool createFrameConstantBuffer();

    nvrhi::DeviceHandle m_device;
    const CGpuBuffersManager* m_buffersManager = nullptr;
    nvrhi::ShaderHandle m_meshShader;
    nvrhi::ShaderHandle m_pixelShader;
    nvrhi::MeshletPipelineHandle m_pipeline;
    nvrhi::BindingLayoutHandle m_bindingLayout;
    nvrhi::BufferHandle m_frameConstantBuffer;
    
  };
}
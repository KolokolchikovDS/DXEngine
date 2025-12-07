module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GeometryPass;

import Engine.Graphics.Core.Types;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;

namespace gfx
{
  export class CGeometryPass final 
  {
  public:
    bool init(nvrhi::IDevice*, const nvrhi::FramebufferInfo&);
    void resize();
    void execute(nvrhi::IFramebuffer&, SMeshBuffers, nvrhi::BufferHandle, const FVector<SRenderItem>&, const SFrameConstants&);

  private:
    bool createShaders();
    bool createInputLayout();
    bool createBindingLayout();
    bool createGraphicPipeline(const nvrhi::FramebufferInfo& fbInfo);
    bool createFrameConstantBuffer();

    nvrhi::DeviceHandle m_device;
    nvrhi::ShaderHandle m_vertexShader;
    nvrhi::ShaderHandle m_pixelShader;
    nvrhi::GraphicsPipelineHandle m_graphicsPipeline;
    nvrhi::CommandListHandle m_commandList;
    nvrhi::InputLayoutHandle m_inputLayout;
    nvrhi::BindingLayoutHandle m_bindingLayout;
    nvrhi::BufferHandle m_frameConstantBuffer;
  };
}
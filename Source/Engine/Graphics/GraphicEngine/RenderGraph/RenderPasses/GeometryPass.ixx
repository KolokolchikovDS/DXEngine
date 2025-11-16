module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.GeometryPass;
import Engine.Graphics.GraphicsEngine.IRenderPass;
import Engine.Foundation.CoreTypes;

namespace gfx
{
  export class CGeometryPass final : public IRenderPass
  {
  public:
    bool init(nvrhi::IDevice*, const nvrhi::FramebufferInfo&) override;
    void resize() override;
    void render(nvrhi::IFramebuffer&) override;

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
    nvrhi::BufferHandle m_drawItemConstantBuffer;
  };
}
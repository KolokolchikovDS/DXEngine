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
    bool init(nvrhi::IDevice*) override;
    void resize() override;
    void render(nvrhi::IFramebuffer*) override;

  private:
    bool createShaders();
    bool createInputLayout();

    nvrhi::DeviceHandle m_device;
    nvrhi::ShaderHandle m_vertexShader;
    nvrhi::ShaderHandle m_pixelShader;
    nvrhi::GraphicsPipelineHandle m_pipeline;
    nvrhi::CommandListHandle m_commandList;
    nvrhi::InputLayoutHandle m_inputLayout;
  };
}
module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.GeometryPass;
import Engine.Graphics.GraphicsEngine.IRenderPass;
import Engine.Foundation.CoreTypes;

namespace gfx
{
  export class CGeometryPass : public IRenderPass
  {
  public:
    bool init(nvrhi::IDevice*) final;
    void resize(int32, int32) final;
    void render(nvrhi::IFramebuffer*) final;

  private:
    nvrhi::DeviceHandle m_rhiDevice;
    nvrhi::ShaderHandle m_vertexShader;
    nvrhi::ShaderHandle m_pixelShader;
    nvrhi::GraphicsPipelineHandle m_pipeline;
    nvrhi::CommandListHandle m_commandList;
  };
}
module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.CompositePass;


namespace gfx
{
  class CCompositePass
  {
  public:
    bool init(nvrhi::IDevice*, const nvrhi::FramebufferInfo&);
    void resize();
    void execute(nvrhi::IFramebuffer*, nvrhi::TextureHandle);


    
  private:
    nvrhi::DeviceHandle m_device;
    nvrhi::CommandListHandle m_commandList;
    
    nvrhi::ShaderHandle m_vertexShader;
    nvrhi::ShaderHandle m_pixelShader;

    nvrhi::GraphicsPipelineHandle m_graphicsPipeline;

    nvrhi::InputLayoutHandle m_inputLayout;
    nvrhi::BindingLayoutHandle m_bindingLayout;
  };
}
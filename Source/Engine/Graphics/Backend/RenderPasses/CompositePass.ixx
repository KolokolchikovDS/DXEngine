module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Backend.CompositePass;


namespace gfx
{
  export class CCompositePass
  {
  public:
    bool init(nvrhi::IDevice*, const nvrhi::FramebufferInfoEx&);
    void resize();
    void execute(nvrhi::CommandListHandle, nvrhi::IFramebuffer*, nvrhi::TextureHandle);
  
  private:
    bool createShaders();
    bool createBindingLayout();
    bool createGraphicPipeline(const nvrhi::FramebufferInfoEx&);
    bool createSampler();

    
    nvrhi::DeviceHandle m_device;
    
    nvrhi::ShaderHandle m_vertexShader;
    nvrhi::ShaderHandle m_pixelShader;

    nvrhi::GraphicsPipelineHandle m_graphicsPipeline;
    nvrhi::BindingLayoutHandle m_bindingLayout;
    nvrhi::SamplerHandle m_sampler;
  };
}
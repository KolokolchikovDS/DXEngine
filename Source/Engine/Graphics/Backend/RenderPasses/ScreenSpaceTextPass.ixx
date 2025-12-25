module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.ScreenSpaceTextPass;

import Engine.Foundation.FileSystem;
import Engine.Graphics.ShaderFactory;
import Engine.Graphics.Utils;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;

namespace gfx
{
  export class CScreenSpaceTextPass
  {
  public:
    bool init(nvrhi::IDevice*, const nvrhi::FramebufferInfoEx&);
    void resize();
    void execute(const nvrhi::FramebufferInfoEx&);
    
    nvrhi::TextureHandle resolveTexture() const noexcept;
    
  private:
    bool createShaders();
    bool createInputLayout();
    bool createBindingLayout();
    bool createGraphicPipeline(const nvrhi::FramebufferInfoEx&);

    bool createTextPassTexture(uint32, uint32);
    bool initFrameBuffer();
    bool createResolveTexture(uint32, uint32);

    nvrhi::DeviceHandle m_device;
    nvrhi::CommandListHandle m_commandList;
    
    nvrhi::ShaderHandle m_meshShader;
    nvrhi::ShaderHandle m_pixelShader;

    nvrhi::MeshletPipelineHandle m_pipeline;

    nvrhi::FramebufferHandle m_textFramebuffer;
    nvrhi::TextureHandle m_renderTextTexture;
    nvrhi::TextureHandle m_resolveTexture;
  };
}
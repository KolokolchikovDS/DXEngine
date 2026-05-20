module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.ScreenSpaceTextPass;

import Engine.Graphics.ShaderFactory;
import Engine.Graphics.Utils;
import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.Core.Types;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import Engine.Foundation.FileSystem;

namespace gfx
{
  export class CScreenSpaceTextPass
  {
  public:
    bool init(nvrhi::IDevice*, const nvrhi::FramebufferInfoEx&, const CRenderResourceManager&);
    void resize();
    void execute(nvrhi::CommandListHandle, const nvrhi::FramebufferInfoEx&, const RenderFrameCounts&);
    
    nvrhi::TextureHandle resultTexture() const noexcept;
    
  private:
    bool createShaders();
    bool createBindingLayout();
    bool createPipeline(const nvrhi::FramebufferInfoEx&);

    bool createTextPassTexture(uint32, uint32);
    bool initFrameBuffer();

    nvrhi::DeviceHandle m_device;
    const CRenderResourceManager* m_buffersManager = nullptr;
    
    nvrhi::ShaderHandle m_meshShader;
    nvrhi::ShaderHandle m_pixelShader;

    nvrhi::MeshletPipelineHandle m_pipeline;

    nvrhi::FramebufferHandle m_textFramebuffer;
    nvrhi::TextureHandle m_renderTextTexture;
    nvrhi::TextureHandle m_msaaTexture;

    nvrhi::BindingLayoutHandle m_bindingLayout;
  };
}
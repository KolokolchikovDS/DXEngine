module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.DebugDrawPass;

import Engine.Graphics.Core.Types;
import Engine.Graphics.RenderResourceManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;

namespace gfx
{
  export class CDebugDrawPass
  {
  public:
    bool init(nvrhi::IDevice*, const nvrhi::FramebufferInfo&, const CRenderResourceManager&);
    void resize();
    void execute(nvrhi::CommandListHandle, const RenderResources&, const RenderFrameCounts&);

  private:
    bool createShaders();
    bool createBindingLayout();
    bool createPipeline(const nvrhi::FramebufferInfo&);

    nvrhi::DeviceHandle m_device;
    const CRenderResourceManager* m_renderResources = nullptr;
    nvrhi::ShaderHandle m_meshShader;
    nvrhi::ShaderHandle m_pixelShader;
    nvrhi::MeshletPipelineHandle m_pipeline;
    nvrhi::BindingLayoutHandle m_bindingLayout;
  };
}
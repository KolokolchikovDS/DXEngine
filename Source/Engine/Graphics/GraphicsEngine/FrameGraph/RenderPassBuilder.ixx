module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RenderPassBuilder;

import Engine.Graphics.RenderPassBuilderUtils;
import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.RenderPass;
import Engine.Graphics.RenderPassDescription;
import Engine.Graphics.ShaderFactory;
import Engine.Graphics.RHI.DX12.FrameManager;


namespace gfx
{
  export class CRenderPassBuilder
  {
  public:
    CRenderPassBuilder(nvrhi::DeviceHandle, const CRenderResourceManager&, const dx12::CD3D12FrameManager&, CShaderFactory&);

    CRenderPass buildRenderPass(CRenderPassDesc, PassExecuteFunction, nvrhi::RenderState = {}) const;

  private:
    nvrhi::DeviceHandle m_device;
    const CRenderResourceManager& m_resourceManager;
    const dx12::CD3D12FrameManager& m_frameManager;
    CShaderFactory& m_shaderFactory;
  };
}
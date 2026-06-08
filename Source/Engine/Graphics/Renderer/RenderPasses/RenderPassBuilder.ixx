module;
#include "Core/CheckMacros.h"

#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RenderPassBuilder;
import :Utils;

import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.RenderPass;
import Engine.Graphics.RenderPassDescription;
import Engine.Graphics.RHI.DX12.FrameManager;


namespace gfx
{
  export class CRenderPassBuilder
  {
  public:
    CRenderPassBuilder(
        nvrhi::DeviceHandle device,
        const CRenderResourceManager& resourceManager,
        const dx12::CD3D12FrameManager& frameManager)
      : m_device(device),
        m_resourceManager(resourceManager),
        m_frameManager{frameManager}
    {
    }

    CRenderPass buildRenderPass(
        const CRenderPassDesc& passDesc,
        PassExecuteFunction executeFunction,
        nvrhi::RenderState renderState = {}) const
    {
      auto bindingLayout = createBindingLayout(m_device, m_resourceManager, passDesc);
      auto bindingSet    = createBindingSet(m_device, m_resourceManager, bindingLayout, passDesc);

      auto pipeline = PipelineVariant{};
      switch (passDesc.type())
      {
        case ERenderPassType::Compute:
          pipeline = createComputePipeline(m_device, bindingLayout, passDesc);
          break;
        case ERenderPassType::Mesh:
          pipeline = createMeshletPipeline(m_device, bindingLayout, passDesc, m_frameManager.framebufferInfo(), std::move(renderState));
          break;
        case ERenderPassType::Graphics:
          pipeline = createGraphicPipeline(m_device, bindingLayout, passDesc, m_frameManager.framebufferInfo(), std::move(renderState));
          break;
        default: BROKEN_INVARIANT("Not implemented")
      }

      return CRenderPass{m_resourceManager, passDesc, bindingSet, pipeline, std::move(executeFunction)};
    }

  private:
    nvrhi::DeviceHandle m_device;
    const CRenderResourceManager& m_resourceManager;
    const dx12::CD3D12FrameManager& m_frameManager;
  };
}
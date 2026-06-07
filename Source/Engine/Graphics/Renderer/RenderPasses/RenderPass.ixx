module;
#include <nvrhi/nvrhi.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.RenderPass;

import Engine.Graphics.RenderPassDescription;
import Engine.Graphics.RenderPassInstance;
import Engine.Graphics.Core.Types;
import Engine.Foundation.CoreTypes;
import Engine.Graphics.RenderResourceManager;

import <functional>;
import <variant>;

export namespace gfx
{
  class CRenderPass;

  using PassExecuteFunction = std::function<void(const CRenderPass&, nvrhi::CommandListHandle, const RenderFrameCounts&)>;
  using PipelineVariant     = std::variant<nvrhi::ComputePipelineHandle, nvrhi::MeshletPipelineHandle, nvrhi::GraphicsPipelineHandle>;

  class CRenderPass
  {
  public:
    CRenderPass(
        const CRenderResourceManager& resourceManager,
        const CRenderPassDesc& passDesc,
        nvrhi::BindingSetHandle bindingSet,
        PipelineVariant pipeline,
        PassExecuteFunction executeFunc)
      : m_resourceManager{resourceManager},
        m_passInstance{passDesc.passInstance()},
        m_type{passDesc.type()},
        m_bindingSet{bindingSet},
        m_pipeline{pipeline},
        m_executeFunc{std::move(executeFunc)}
    {
    }

    void updateBindingSet(nvrhi::BindingSetHandle bindingSet) noexcept { m_bindingSet = bindingSet; }
    nvrhi::BindingSetHandle bindingSet() const noexcept { return m_bindingSet; }

    void update(nvrhi::BindingSetHandle bindingSet, PipelineVariant pipeline) noexcept
    {
      m_bindingSet = bindingSet;
      m_pipeline   = pipeline;
    }

    void disable() noexcept { m_disabled = true; }
    void activate() noexcept { m_disabled = false; }

    void execute(nvrhi::CommandListHandle cmdList, const RenderFrameCounts& counts)
    {
      if (!m_disabled)
        m_executeFunc(*this, cmdList, counts);
    }

    const CRenderResourceManager& resourceManager() const noexcept { return m_resourceManager; }

    const PipelineVariant& pipeline() const noexcept { return m_pipeline; }
    nvrhi::ComputePipelineHandle computePipeline() const noexcept { return std::get<nvrhi::ComputePipelineHandle>(m_pipeline); }
    nvrhi::MeshletPipelineHandle meshletPipeline() const noexcept { return std::get<nvrhi::MeshletPipelineHandle>(m_pipeline); }
    nvrhi::GraphicsPipelineHandle graphicPipeline() const noexcept { return std::get<nvrhi::GraphicsPipelineHandle>(m_pipeline); }

  private:
    const CRenderResourceManager& m_resourceManager;
    ERenderPassInstance m_passInstance   = ERenderPassInstance::Undefined;
    ERenderPassType m_type               = ERenderPassType::Graphics;
    nvrhi::BindingSetHandle m_bindingSet = nullptr;
    PipelineVariant m_pipeline;
    PassExecuteFunction m_executeFunc{};
    bool m_disabled = false;
  };
}
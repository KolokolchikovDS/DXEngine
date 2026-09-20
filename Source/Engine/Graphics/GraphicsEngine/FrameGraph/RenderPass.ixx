module;
#include <nvrhi/nvrhi.h>
#include <functional>
#include <variant>
export module Engine.Graphics.RenderPass;

import Engine.Graphics.RenderPassDescription;
import Engine.Graphics.RenderPassInstance;
import Engine.Graphics.Core.Types;
import Engine.Foundation.CoreTypes;
import Engine.Graphics.RenderResourceManager;


namespace gfx
{
  export class CRenderPass;

  export using PassExecuteFunction = std::function<void(const CRenderPass&, nvrhi::CommandListHandle, const RenderFrameContext&)>;
  export using PipelineVariant = std::variant<nvrhi::ComputePipelineHandle, nvrhi::MeshletPipelineHandle, nvrhi::GraphicsPipelineHandle>;

  class CRenderPass
  {
  public:
    CRenderPass(
        const CRenderResourceManager& resourceManager,
        CRenderPassDesc passDesc,
        nvrhi::BindingLayoutHandle layout,
        nvrhi::BindingSetHandle bindingSet,
        PipelineVariant pipeline,
        PassExecuteFunction executeFunc,
        nvrhi::MeshletPipelineHandle wireframePipeline = nullptr,
        nvrhi::MeshletPipelineHandle extraMeshletPipeline = nullptr,
        nvrhi::MeshletPipelineHandle doubleSidedMeshletPipeline = nullptr,
        nvrhi::MeshletPipelineHandle doubleSidedExtraMeshletPipeline = nullptr,
        nvrhi::MeshletPipelineHandle gBufferMeshletPipeline = nullptr,
        nvrhi::MeshletPipelineHandle gBufferDoubleSidedMeshletPipeline = nullptr)
      : m_resourceManager{resourceManager},
        m_passDesc{std::move(passDesc)},
        m_bindingLayout{layout},
        m_bindingSet{bindingSet},
        m_pipeline{pipeline},
        m_wireframePipeline{wireframePipeline},
        m_extraMeshletPipeline{extraMeshletPipeline},
        m_gBufferMeshletPipeline{gBufferMeshletPipeline},
        m_gBufferDoubleSidedMeshletPipeline{gBufferDoubleSidedMeshletPipeline},
        m_doubleSidedMeshletPipeline{doubleSidedMeshletPipeline},
        m_doubleSidedExtraMeshletPipeline{doubleSidedExtraMeshletPipeline},
        m_executeFunc{std::move(executeFunc)}
    {
    }

    void updateBindingSet(nvrhi::BindingSetHandle bindingSet) noexcept { m_bindingSet = bindingSet; }
    nvrhi::BindingSetHandle bindingSet() const noexcept { return m_bindingSet; }

    nvrhi::BindingLayoutHandle bindingLayout() const noexcept { return m_bindingLayout; }
    
    const CRenderPassDesc& passDesc() const noexcept { return m_passDesc; }

    void update(nvrhi::BindingSetHandle bindingSet, PipelineVariant pipeline) noexcept
    {
      m_bindingSet = bindingSet;
      m_pipeline   = pipeline;
    }

    void disable() noexcept { m_disabled = true; }
    void activate() noexcept { m_disabled = false; }

    void execute(nvrhi::CommandListHandle cmdList, const RenderFrameContext& context) const
    {
      if (!m_disabled)
        m_executeFunc(*this, cmdList, context);
    }

    const CRenderResourceManager& resourceManager() const noexcept { return m_resourceManager; }

    const PipelineVariant& pipeline() const noexcept { return m_pipeline; }
    nvrhi::ComputePipelineHandle computePipeline() const noexcept { return std::get<nvrhi::ComputePipelineHandle>(m_pipeline); }
    nvrhi::MeshletPipelineHandle meshletPipeline() const noexcept { return std::get<nvrhi::MeshletPipelineHandle>(m_pipeline); }
    nvrhi::GraphicsPipelineHandle graphicsPipeline() const noexcept { return std::get<nvrhi::GraphicsPipelineHandle>(m_pipeline); }

    nvrhi::MeshletPipelineHandle wireframeMeshletPipeline() const noexcept { return m_wireframePipeline; }
    nvrhi::MeshletPipelineHandle extraMeshletPipeline() const noexcept { return m_extraMeshletPipeline; }

    // The two surface-writing variants of the meshlet draw: same geometry stage, the pixel shader of
    // "MeshletGBuffer" instead of "MeshletDraw".
    nvrhi::MeshletPipelineHandle gBufferMeshletPipeline() const noexcept { return m_gBufferMeshletPipeline; }
    nvrhi::MeshletPipelineHandle gBufferDoubleSidedMeshletPipeline() const noexcept { return m_gBufferDoubleSidedMeshletPipeline; }
    nvrhi::MeshletPipelineHandle doubleSidedMeshletPipeline() const noexcept { return m_doubleSidedMeshletPipeline; }
    nvrhi::MeshletPipelineHandle doubleSidedExtraMeshletPipeline() const noexcept { return m_doubleSidedExtraMeshletPipeline; }

  private:
    const CRenderResourceManager& m_resourceManager;
    CRenderPassDesc m_passDesc;
    nvrhi::BindingLayoutHandle m_bindingLayout = nullptr;
    nvrhi::BindingSetHandle m_bindingSet       = nullptr;
    PipelineVariant m_pipeline;
    nvrhi::MeshletPipelineHandle m_wireframePipeline = nullptr;
    nvrhi::MeshletPipelineHandle m_extraMeshletPipeline = nullptr;
    nvrhi::MeshletPipelineHandle m_gBufferMeshletPipeline = nullptr;
    nvrhi::MeshletPipelineHandle m_gBufferDoubleSidedMeshletPipeline = nullptr;
    nvrhi::MeshletPipelineHandle m_doubleSidedMeshletPipeline = nullptr;
    nvrhi::MeshletPipelineHandle m_doubleSidedExtraMeshletPipeline = nullptr;
    PassExecuteFunction m_executeFunc{};
    bool m_disabled = false;
  };
}
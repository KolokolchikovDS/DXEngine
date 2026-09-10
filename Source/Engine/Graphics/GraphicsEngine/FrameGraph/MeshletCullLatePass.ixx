module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedConstants.h>
export module Engine.Graphics.MeshletCullLatePassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export void registerMeshletCullLatePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::MeshletCullLate;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "MeshletCull"};
    passDesc.addResource(pushConstantsDesc(sizeof(uint32)))
            .addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(structuredBufferSrvDesc(EBufferInstance::VisibleInstanceMatrices))
            .addResource(structuredBufferSrvDesc(EBufferInstance::MeshletBounds))
            .addResource(structuredBufferSrvDesc(EBufferInstance::MeshletCandidates))
            .addResource(structuredBufferSrvDesc(EBufferInstance::Materials))
            .addResource(rawBufferSrvDesc(EBufferInstance::MeshletVisibilityPrev))
            .addResource(rawBufferSrvDesc(EBufferInstance::InstanceVisibilityPrev))
            .addResource(structuredBufferSrvDesc(EBufferInstance::HzbCurr))
            .addResource(structuredBufferSrvDesc(EBufferInstance::HzbPrev))
            .addResource(rawBufferSrvDesc(EBufferInstance::MeshletSuspectPrev))
            .addResource(rawBufferUavDesc(EBufferInstance::FrameCounts))
            .addResource(structuredBufferUavDesc(EBufferInstance::VisibleMeshlets))
            .addResource(structuredBufferUavDesc(EBufferInstance::TransparentVisibleMeshlets))
            .addResource(rawBufferUavDesc(EBufferInstance::MeshletVisibilityCurr))
            .addResource(rawBufferUavDesc(EBufferInstance::MeshletSuspectCurr));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext&)
    {
      const auto& resources = pass.resourceManager();

      auto state = createComputeState(pass);
      state.indirectParams = resources.bufferHandle(EBufferInstance::MeshletCullArgs);
      cmdList->setComputeState(state);

      uint32 passIndex = CULL_PASS_LATE;
      cmdList->setPushConstants(&passIndex, sizeof(uint32));
      cmdList->dispatchIndirect(0);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}
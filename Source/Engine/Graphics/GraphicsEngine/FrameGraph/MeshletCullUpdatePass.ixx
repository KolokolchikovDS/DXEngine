module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedConstants.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.MeshletCullUpdatePassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export void registerMeshletCullUpdatePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::MeshletCullUpdate;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "MeshletCull"};
    passDesc.addResource(pushConstantsDesc(sizeof(uint32)))
            .addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(structuredBufferSrvDesc(EBufferInstance::VisibleInstanceMatrices))
            .addResource(structuredBufferSrvDesc(EBufferInstance::MeshletBounds))
            .addResource(structuredBufferSrvDesc(EBufferInstance::MeshletCandidates))
            .addResource(structuredBufferSrvDesc(EBufferInstance::Materials))
            .addResource(rawBufferSrvDesc(EBufferInstance::MeshletVisibilityPrev))
            .addResource(rawBufferSrvDesc(EBufferInstance::InstanceVisibilityPrev))
            .addResource(structuredBufferSrvDesc(EBufferInstance::HzbPrev))
            .addResource(structuredBufferSrvDesc(EBufferInstance::HzbCurr))
            .addResource(rawBufferSrvDesc(EBufferInstance::MeshletSuspectPrev))
            .addResource(rawBufferUavDesc(EBufferInstance::FrameCounts))
            .addResource(structuredBufferUavDesc(EBufferInstance::VisibleMeshlets))
            .addResource(structuredBufferUavDesc(EBufferInstance::TransparentVisibleMeshlets))
            .addResource(rawBufferUavDesc(EBufferInstance::MeshletVisibilityCurr))
            .addResource(rawBufferUavDesc(EBufferInstance::MeshletSuspectCurr));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      // The update phase re-tests the early-pass meshlets against the updated HZB; it has no
      // consumers when the HZB occlusion is disabled. In the culling preview the CullingDepth
      // pass renders the full set from the culling camera, so the update build and this pass
      // run against the frozen camera's depth as well.
      if ((context.cullingFlags & CULL_FLAG_GPU_OCCLUSION_HZB) == 0)
        return;

      const auto& resources = pass.resourceManager();

      auto state = createComputeState(pass);
      state.indirectParams = resources.bufferHandle(EBufferInstance::MeshletCullArgs);
      cmdList->setComputeState(state);

      uint32 passIndex = CULL_PASS_UPDATE;
      cmdList->setPushConstants(&passIndex, sizeof(uint32));
      cmdList->dispatchIndirect(0);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}

module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedConstants.h>
export module Engine.Graphics.ShadowWavePassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  // Brute-force shadow wave: same culling shaders with CULL_PASS_SHADOW, running
  // first while the candidate/visible/args buffers are still scratch. The shadow
  // depth passes consume the results immediately; the early wave clears and
  // overwrites everything afterwards. Costs merge into the base statistics rows.
  export void registerInstanceCullShadowPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::InstanceCullShadow;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "InstanceCull"};
    passDesc.addResource(pushConstantsDesc(sizeof(uint32) * 2))
            .addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(structuredBufferSrvDesc(EBufferInstance::InstancesBatches))
            .addResource(structuredBufferSrvDesc(EBufferInstance::InstanceTransforms))
            .addResource(structuredBufferSrvDesc(EBufferInstance::MeshletLods))
            .addResource(structuredBufferSrvDesc(EBufferInstance::Meshlets))
            .addResource(rawBufferSrvDesc(EBufferInstance::InstanceVisibilityPrev))
            .addResource(rawBufferUavDesc(EBufferInstance::FrameCounts))
            .addResource(structuredBufferUavDesc(EBufferInstance::MeshletCandidates))
            .addResource(structuredBufferUavDesc(EBufferInstance::VisibleInstanceMatrices))
            .addResource(rawBufferUavDesc(EBufferInstance::InstanceVisibilityCurr));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      const auto& resources = pass.resourceManager();
      clearBuffer(cmdList, resources, EBufferInstance::FrameCounts);

      cmdList->setComputeState(createComputeState(pass));

      struct InstanceCullPushConstants
      {
        uint32 instanceCount;
        uint32 passIndex;
      };
      InstanceCullPushConstants constants{
          .instanceCount = static_cast<uint32>(context.counts.instanceCount),
          .passIndex     = CULL_PASS_SHADOW,
      };
      cmdList->setPushConstants(&constants, sizeof(constants));
      const uint32 dispatchX = (constants.instanceCount + COMPUTE_GROUP_SIZE_X - 1) / COMPUTE_GROUP_SIZE_X;
      cmdList->dispatch(dispatchX, 1, 1);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }

  export void registerMeshletCullArgsShadowPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::MeshletCullArgsShadow;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "MeshletCullArgs"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(rawBufferSrvDesc(EBufferInstance::FrameCounts))
            .addResource(structuredBufferUavDesc(EBufferInstance::MeshletCullArgs));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext&)
    {
      const auto& resources = pass.resourceManager();
      clearBuffer(cmdList, resources, EBufferInstance::MeshletCullArgs);

      cmdList->setComputeState(createComputeState(pass));
      cmdList->dispatch(1, 1, 1);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }

  export void registerMeshletCullShadowPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::MeshletCullShadow;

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

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext&)
    {
      const auto& resources = pass.resourceManager();

      auto state = createComputeState(pass);
      state.indirectParams = resources.bufferHandle(EBufferInstance::MeshletCullArgs);
      cmdList->setComputeState(state);

      uint32 passIndex = CULL_PASS_SHADOW;
      cmdList->setPushConstants(&passIndex, sizeof(uint32));
      cmdList->dispatchIndirect(0);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }

  export void registerMeshletDrawArgsShadowPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::MeshletDrawArgsShadow;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "MeshletDrawArgs"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(rawBufferSrvDesc(EBufferInstance::FrameCounts))
            .addResource(structuredBufferUavDesc(EBufferInstance::MeshletDrawArgs));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext&)
    {
      const auto& resources = pass.resourceManager();
      clearBuffer(cmdList, resources, EBufferInstance::MeshletDrawArgs);

      cmdList->setComputeState(createComputeState(pass));
      cmdList->dispatch(1, 1, 1);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}

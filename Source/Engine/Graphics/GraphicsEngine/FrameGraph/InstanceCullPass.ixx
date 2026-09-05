module;
#include <nvrhi/nvrhi.h>
#include  <Shared/SharedConstants.h>
export module Engine.Graphics.InstanceCullPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;

namespace gfx
{
  export void registerInstanceCullPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::InstanceCull;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "InstanceCull"};
    passDesc.addResource(pushConstantsDesc(sizeof(uint32)))
            .addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(structuredBufferSrvDesc(EBufferInstance::InstancesBatches))
            .addResource(structuredBufferSrvDesc(EBufferInstance::InstanceTransforms))
            .addResource(structuredBufferSrvDesc(EBufferInstance::MeshletLods))
            .addResource(structuredBufferSrvDesc(EBufferInstance::Meshlets))
            .addResource(rawBufferUavDesc(EBufferInstance::FrameCounts))
            .addResource(structuredBufferUavDesc(EBufferInstance::MeshletCandidates))
            .addResource(structuredBufferUavDesc(EBufferInstance::VisibleInstanceMatrices));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      const auto& resources = pass.resourceManager();
      clearBuffer(cmdList, resources, EBufferInstance::FrameCounts);

      cmdList->setComputeState(createComputeState(pass));

      uint32 instanceCount = static_cast<uint32>(context.counts.instanceCount);
      cmdList->setPushConstants(&instanceCount, sizeof(uint32));
      const uint32 dispatchX = (instanceCount + COMPUTE_GROUP_SIZE_X - 1) / COMPUTE_GROUP_SIZE_X;
      cmdList->dispatch(dispatchX, 1, 1);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}
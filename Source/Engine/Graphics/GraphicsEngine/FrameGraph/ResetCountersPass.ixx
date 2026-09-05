module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.ResetCountersPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export void registerResetCountersPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::ResetCounters;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "ResetCounters"};
    passDesc.addResource(rawBufferUavDesc(EBufferInstance::FrameCounts));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext&)
    {
      cmdList->setComputeState(createComputeState(pass));
      cmdList->dispatch(1, 1, 1);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}
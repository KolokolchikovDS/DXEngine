module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.MeshletDrawArgsPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export void registerMeshletDrawArgsPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::MeshletDrawArgs;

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

  export void registerMeshletDrawArgsLatePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::MeshletDrawArgsLate;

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
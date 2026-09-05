module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.MeshletCullArgsPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export void registerMeshletCullArgsPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::MeshletCullArgs;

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

  export void registerMeshletCullArgsLatePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::MeshletCullArgsLate;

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
}
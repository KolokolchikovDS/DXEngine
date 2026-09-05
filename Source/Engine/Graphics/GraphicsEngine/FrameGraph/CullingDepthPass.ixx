module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.CullingDepthPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export void registerCullingDepthPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::CullingDepth;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Meshlet, "MeshletDepth"};
    passDesc.addResource(pushConstantsDesc(sizeof(uint32)))
            .addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(rawBufferSrvDesc(EBufferInstance::MeshletVertexPositions))
            .addResource(structuredBufferSrvDesc(EBufferInstance::MeshletTriangles))
            .addResource(structuredBufferSrvDesc(EBufferInstance::VisibleMeshlets))
            .addResource(structuredBufferSrvDesc(EBufferInstance::VisibleInstanceMatrices))
            .addResource(rawBufferSrvDesc(EBufferInstance::FrameCounts));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      // Only the culling preview renders the camera-1 depth buffer; normally the HZB seeds
      // from the early draw's depth.
      if ((context.cullingFlags & CULL_FLAG_CULLING_PREVIEW) == 0)
        return;

      nvrhi::utils::ClearColorAttachment(cmdList, context.pFrameBuffer, 0, nvrhi::Color(1.0f));
      nvrhi::utils::ClearDepthStencilAttachment(cmdList, context.pFrameBuffer, 1, 0);

      auto state = createMeshletState(pass, context.pFrameBuffer, pass.meshletPipeline());
      state.indirectParams = pass.resourceManager().bufferHandle(EBufferInstance::MeshletDrawArgs);
      cmdList->setMeshletState(state);

      constexpr uint32 opaqueDrawListIndex = 0;
      cmdList->setPushConstants(&opaqueDrawListIndex, sizeof(uint32));
      cmdList->dispatchMeshIndirect(0, 1);
    };

    nvrhi::RenderState renderState{};
    renderState.rasterState.cullMode                = nvrhi::RasterCullMode::None;
    renderState.blendState.targets[0].colorWriteMask = static_cast<nvrhi::ColorMask>(0);

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc), std::move(renderState)));
  }
}
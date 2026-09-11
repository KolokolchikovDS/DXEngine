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
    passDesc.setUseBindlessTextures(true)
            .setRendersToScene(true)
            .addResource(pushConstantsDesc(sizeof(uint32) * 3))
            .addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(rawBufferSrvDesc(EBufferInstance::MeshletVertexPositions))
            .addResource(structuredBufferSrvDesc(EBufferInstance::MeshletTriangles))
            .addResource(structuredBufferSrvDesc(EBufferInstance::VisibleMeshlets))
            .addResource(structuredBufferSrvDesc(EBufferInstance::VisibleInstanceMatrices))
            .addResource(rawBufferSrvDesc(EBufferInstance::FrameCounts))
            .addResource(rawBufferSrvDesc(EBufferInstance::MeshletVertexAttributes))
            .addResource(structuredBufferSrvDesc(EBufferInstance::Materials))
            .addResource(samplerDesc(ESamplerInstance::AnisotropicWrap))
            .addResource(samplerDesc(ESamplerInstance::LinearClamp))
            .addResource(samplerDesc(ESamplerInstance::PointWrap))
            .addResource(samplerDesc(ESamplerInstance::PointClamp));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      // Only the culling preview renders the frozen-camera depth buffer. It runs after the late
      // draw with the full visible set so the HZB update build can re-test the early-pass
      // meshlets against the complete occlusion of the culling camera.
      if ((context.cullingFlags & CULL_FLAG_CULLING_PREVIEW) == 0 ||
          (context.cullingFlags & CULL_FLAG_GPU_OCCLUSION_HZB) == 0)
        return;

      // Runs after the late color draw, so only the depth attachment is re-cleared; the color
      // attachments keep the rendered frame.
      nvrhi::utils::ClearDepthStencilAttachment(cmdList, context.pFrameBuffer, 1.0f, 0);

      auto state = createMeshletState(pass, context.pFrameBuffer, pass.meshletPipeline());
      state.indirectParams = pass.resourceManager().bufferHandle(EBufferInstance::MeshletDrawArgs);
      state.addBindingSet(pass.resourceManager().bindlessTextureTable());
      cmdList->setMeshletState(state);

      // Draw list 0 (opaque) from the culling camera.
      constexpr uint32 pushConstants[3] = {0, VIEW_KIND_CAMERA, 0};
      cmdList->setPushConstants(pushConstants, sizeof(pushConstants));
      cmdList->dispatchMeshIndirect(0, 1);
    };

    nvrhi::RenderState renderState{};
    renderState.rasterState.cullMode                = nvrhi::RasterCullMode::None;
    renderState.blendState.targets[0].colorWriteMask = static_cast<nvrhi::ColorMask>(0);
    renderState.blendState.targets[1].colorWriteMask = static_cast<nvrhi::ColorMask>(0);
    renderState.blendState.targets[2].colorWriteMask = static_cast<nvrhi::ColorMask>(0);

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc), std::move(renderState)));
  }
}
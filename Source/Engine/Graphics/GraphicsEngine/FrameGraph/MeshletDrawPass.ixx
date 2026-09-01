module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.MeshletDrawPassRegistry;

import Engine.Graphics.FrameGraph;
import Engine.Graphics.RenderPassBuilder;
import Engine.Graphics.RenderPassDescription;
import Engine.Graphics.RenderPassInstance;
import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.RenderPass;
import Engine.Graphics.Core.Types;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export void registerMeshletDrawPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::MeshletDraw;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Meshlet, "MeshletDraw"};
    passDesc.setUseBindlessTextures(true)
            .setWireframeVariant(true)
            .addResource(pushConstantsDesc(sizeof(uint32)))
            .addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(rawBufferSrvDesc(EBufferInstance::MeshletVertexPositions))
            .addResource(rawBufferSrvDesc(EBufferInstance::MeshletVertexAttributes))
            .addResource(structuredBufferSrvDesc(EBufferInstance::MeshletTriangles))
            .addResource(structuredBufferSrvDesc(EBufferInstance::VisibleMeshlets))
            .addResource(structuredBufferSrvDesc(EBufferInstance::VisibleInstanceMatrices))
            .addResource(rawBufferSrvDesc(EBufferInstance::FrameCounts))
            .addResource(structuredBufferSrvDesc(EBufferInstance::Materials))
            .addResource(structuredBufferSrvDesc(EBufferInstance::TransparentVisibleMeshlets))
            .addResource(samplerDesc(ESamplerInstance::AnisotropicWrap));

    nvrhi::RenderState transparentState;
    transparentState.blendState.targets[0].blendEnable     = true;
    transparentState.blendState.targets[0].srcBlend        = nvrhi::BlendFactor::SrcAlpha;
    transparentState.blendState.targets[0].destBlend       = nvrhi::BlendFactor::InvSrcAlpha;
    transparentState.blendState.targets[0].srcBlendAlpha   = nvrhi::BlendFactor::One;
    transparentState.blendState.targets[0].destBlendAlpha  = nvrhi::BlendFactor::One;
    transparentState.depthStencilState.depthTestEnable     = true;
    transparentState.depthStencilState.depthWriteEnable    = false;
    passDesc.setExtraMeshletPipeline("MeshletDraw", transparentState);

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      nvrhi::utils::ClearColorAttachment(cmdList, context.pFrameBuffer, 0, nvrhi::Color(1.0f));
      nvrhi::utils::ClearDepthStencilAttachment(cmdList, context.pFrameBuffer, 1, 0);

      const auto buildState = [&pass, &context](nvrhi::MeshletPipelineHandle pipeline)
      {
        nvrhi::MeshletState state;
        state.pipeline       = pipeline;
        state.framebuffer    = context.pFrameBuffer;
        state.indirectParams = pass.resourceManager().bufferHandle(EBufferInstance::MeshletDrawArgs);
        state.addBindingSet(pass.bindingSet());
        state.addBindingSet(pass.resourceManager().bindlessTextureTable());
        state.viewport.addViewportAndScissorRect(context.pFrameBuffer->getFramebufferInfo().getViewport());
        return state;
      };

      const auto isWireframe = context.renderMode == RENDER_MODE_WIREFRAME;
      const auto opaquePipeline = isWireframe ? pass.wireframeMeshletPipeline() : pass.meshletPipeline();
      const auto transparentPipeline = isWireframe ? pass.wireframeMeshletPipeline() : pass.extraMeshletPipeline();

      constexpr uint32 opaqueDrawListIndex      = 0;
      constexpr uint32 transparentDrawListIndex = 1;

      cmdList->setMeshletState(buildState(opaquePipeline));
      cmdList->setPushConstants(&opaqueDrawListIndex, sizeof(uint32));
      cmdList->dispatchMeshIndirect(0, 1);

      cmdList->setMeshletState(buildState(transparentPipeline));
      cmdList->setPushConstants(&transparentDrawListIndex, sizeof(uint32));
      cmdList->dispatchMeshIndirect(sizeof(DispatchIndirectArgs), 1);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}

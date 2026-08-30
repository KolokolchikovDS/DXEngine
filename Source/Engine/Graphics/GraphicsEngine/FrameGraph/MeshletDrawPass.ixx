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
            .addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(rawBufferSrvDesc(EBufferInstance::MeshletVertexPositions))
            .addResource(rawBufferSrvDesc(EBufferInstance::MeshletVertexAttributes))
            .addResource(structuredBufferSrvDesc(EBufferInstance::MeshletTriangles))
            .addResource(structuredBufferSrvDesc(EBufferInstance::VisibleMeshlets))
            .addResource(structuredBufferSrvDesc(EBufferInstance::VisibleInstanceMatrices))
            .addResource(rawBufferSrvDesc(EBufferInstance::FrameCounts))
            .addResource(structuredBufferSrvDesc(EBufferInstance::Materials))
            .addResource(samplerDesc(ESamplerInstance::AnisotropicWrap))
            .addResource(rawBufferUavDesc(EBufferInstance::LightingDebug));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      cmdList->clearBufferUInt(pass.resourceManager().bufferHandle(EBufferInstance::LightingDebug), 0);

      nvrhi::utils::ClearColorAttachment(cmdList, context.pFrameBuffer, 0, nvrhi::Color(1.0f));
      nvrhi::utils::ClearDepthStencilAttachment(cmdList, context.pFrameBuffer, 1, 0);

      nvrhi::MeshletState state;
      state.pipeline       = context.renderMode == RENDER_MODE_WIREFRAME ? pass.wireframeMeshletPipeline() : pass.meshletPipeline();
      state.framebuffer    = context.pFrameBuffer;
      state.indirectParams = pass.resourceManager().bufferHandle(EBufferInstance::MeshletDrawArgs);
      state.addBindingSet(pass.bindingSet());
      state.addBindingSet(pass.resourceManager().bindlessTextureTable());
      state.viewport.addViewportAndScissorRect(context.pFrameBuffer->getFramebufferInfo().getViewport());

      cmdList->setMeshletState(state);

      cmdList->dispatchMeshIndirect(0, 1);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}
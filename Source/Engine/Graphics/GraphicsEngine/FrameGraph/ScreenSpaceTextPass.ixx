module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
#include "Shared/SharedRenderTypes.h"
export module Engine.Graphics.ScreenSpaceTextPassRegistry;

import Engine.Graphics.FrameGraph;
import Engine.Graphics.RenderPassBuilder;
import Engine.Graphics.RenderPassDescription;
import Engine.Graphics.RenderPassInstance;
import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.RenderPass;
import Engine.Graphics.Core.Types;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;


namespace gfx
{
  export void registerScreenSpaceTextPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::ScreenSpaceText;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Meshlet, "ScreenSpaceText", "ScreenSpaceText"};
    passDesc
    .addResource(structuredBufferSrvDesc(EBufferInstance::GlyphVertices))
    .addResource(structuredBufferSrvDesc(EBufferInstance::GlyphTriangles))
    .addResource(structuredBufferSrvDesc(EBufferInstance::GlyphPrimitives))
    .addResource(structuredBufferSrvDesc(EBufferInstance::GlyphRenderItems))
    .addResource(structuredBufferSrvDesc(EBufferInstance::TextRenderQueue))
    .addResource(pushConstantsDesc(sizeof(Matrix)));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      auto msaaTexture = pass.resourceManager().textureHandle(ETextureInstance::ScreenSpaceTextMsaa);
      cmdList->clearTextureFloat(msaaTexture, nvrhi::TextureSubresourceSet{}, nvrhi::Color(0.0f));

      nvrhi::FramebufferDesc fbDesc;
      fbDesc.addColorAttachment(msaaTexture);
      auto textFramebuffer = context.device->createFramebuffer(fbDesc);
      
      nvrhi::MeshletState state;
      state.pipeline    = pass.meshletPipeline();
      state.framebuffer = textFramebuffer;
      state.addBindingSet(pass.bindingSet());

      nvrhi::ViewportState viewportState;
      const auto width  = static_cast<float>(textFramebuffer->getFramebufferInfo().width);
      const auto height = static_cast<float>(textFramebuffer->getFramebufferInfo().height);
      viewportState.addViewportAndScissorRect(nvrhi::Viewport(width, height));
      state.viewport = viewportState;
      cmdList->setMeshletState(state);

      const auto projMatrix = math::createOrthoOffCenterLH(width, height).transpose();
      cmdList->setPushConstants(&projMatrix, sizeof(Matrix));

      cmdList->dispatchMesh(static_cast<uint32>(context.counts.glyphCount));

      auto resolveTexture = pass.resourceManager().textureHandle(ETextureInstance::ScreenSpaceTextResolveTexture);
      cmdList->resolveTexture(resolveTexture, nvrhi::TextureSubresourceSet{}, msaaTexture, nvrhi::TextureSubresourceSet{});
    };

    nvrhi::RenderState renderState{};
    renderState.depthStencilState.depthTestEnable = false;
    renderState.rasterState.cullMode              = nvrhi::RasterCullMode::None;
    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc), std::move(renderState)));
  }
}
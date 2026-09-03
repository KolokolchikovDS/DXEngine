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

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Meshlet, "ScreenSpaceText"};
    passDesc
    .setExtraMeshletPipeline("DebugBackground")
    .addResource(structuredBufferSrvDesc(EBufferInstance::GlyphVertices))
    .addResource(structuredBufferSrvDesc(EBufferInstance::GlyphTriangles))
    .addResource(structuredBufferSrvDesc(EBufferInstance::GlyphPrimitives))
    .addResource(structuredBufferSrvDesc(EBufferInstance::GlyphRenderItems))
    .addResource(structuredBufferSrvDesc(EBufferInstance::TextRenderQueue))
    .addResource(structuredBufferSrvDesc(EBufferInstance::TextGroupMap))
    .addResource(pushConstantsDesc(sizeof(Matrix) + sizeof(Vec4)));

    PassExecuteFunction execFunc = [textFramebuffer = nvrhi::FramebufferHandle{}](
                                     const CRenderPass& pass,
                                     nvrhi::CommandListHandle cmdList,
                                     const RenderFrameContext& context) mutable
    {
      auto msaaTexture = pass.resourceManager().textureHandle(ETextureInstance::ScreenSpaceTextMsaa);
      cmdList->clearTextureFloat(msaaTexture, nvrhi::TextureSubresourceSet{}, nvrhi::Color(0.0f));

      if (!textFramebuffer || textFramebuffer->getDesc().colorAttachments[0].texture != msaaTexture)
      {
        nvrhi::FramebufferDesc fbDesc;
        fbDesc.addColorAttachment(msaaTexture);
        textFramebuffer = context.device->createFramebuffer(fbDesc);
      }

      const auto& framebufferInfo = textFramebuffer->getFramebufferInfo();
      const auto width            = static_cast<float>(framebufferInfo.width);
      const auto height           = static_cast<float>(framebufferInfo.height);

      nvrhi::ViewportState viewportState;
      viewportState.addViewportAndScissorRect(nvrhi::Viewport(width, height));

      struct DebugTextConstants
      {
        Matrix projMatrix;
        Vec4 panelRect;
      };
      DebugTextConstants constants;
      constants.projMatrix = math::createOrthoOffCenterLH(width, height).transpose();
      constants.panelRect  = context.debugPanelRect;

      if (context.counts.glyphCount > 0 && context.debugPanelRect.w() > 0.0f)
      {
        nvrhi::MeshletState bgState;
        bgState.pipeline    = pass.extraMeshletPipeline();
        bgState.framebuffer = textFramebuffer;
        bgState.addBindingSet(pass.bindingSet());
        bgState.viewport = viewportState;
        cmdList->setMeshletState(bgState);
        cmdList->setPushConstants(&constants, sizeof(constants));
        cmdList->dispatchMesh(1);
      }

      nvrhi::MeshletState state;
      state.pipeline    = pass.meshletPipeline();
      state.framebuffer = textFramebuffer;
      state.addBindingSet(pass.bindingSet());
      state.viewport = viewportState;
      cmdList->setMeshletState(state);

      cmdList->setPushConstants(&constants, sizeof(constants));

      // One mesh-shader group per glyphlet; the group map (TextGroupMap) resolves each group to its glyphlet
      cmdList->dispatchMesh(static_cast<uint32>(context.counts.glyphGroups));

      auto resolveTexture = pass.resourceManager().textureHandle(ETextureInstance::ScreenSpaceTextResolveTexture);
      cmdList->resolveTexture(resolveTexture, nvrhi::TextureSubresourceSet{}, msaaTexture, nvrhi::TextureSubresourceSet{});
    };

    nvrhi::RenderState renderState{};
    renderState.depthStencilState.depthTestEnable = false;
    renderState.rasterState.cullMode              = nvrhi::RasterCullMode::None;
    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc), std::move(renderState)));
  }
}
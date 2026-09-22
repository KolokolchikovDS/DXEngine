module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.SunShadowPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  namespace
  {
    // Push constants mirror MeshletDepth.hlsl: draw list + view kind + cascade index.
    struct CascadePushConstants
    {
      uint32 drawListIndex = 0;
      uint32 viewKind      = VIEW_KIND_SUN_CASCADE;
      uint32 viewIndex     = 0;
    };
  }

  export void registerSunShadowPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::SunShadow;

    // Must match the sun shadow framebuffer: dummy colors plus D32 depth.
    auto shadowFramebufferInfo = nvrhi::FramebufferInfo{};
    shadowFramebufferInfo.addColorFormat(nvrhi::Format::R8_UNORM);
    shadowFramebufferInfo.addColorFormat(nvrhi::Format::R8_UNORM);
    shadowFramebufferInfo.setDepthFormat(nvrhi::Format::D32);

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Meshlet, "MeshletDepth"};
    passDesc.setUseBindlessTextures(true)
            .setFramebufferInfoOverride(shadowFramebufferInfo)
            .addResource(pushConstantsDesc(sizeof(CascadePushConstants)))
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
      // Night mode has no sun: skip the render, the map stays stale but unused.
      if (context.renderMode == RENDER_MODE_NIGHT)
        return;

      // The cascades stay fresh in every path, including the ray traced one: the opaque shading takes
      // its sun shadows from tracing, but the forward transparents (window glass) shade with their own
      // surface against these cascades, and a frozen map would hang the previous camera's shadows on
      // them while the cascade boxes are already refit to the new frustum.

      auto* shadowFramebuffer = pass.resourceManager().sunShadowFramebuffer();
      nvrhi::utils::ClearDepthStencilAttachment(cmdList, shadowFramebuffer, 1.0f, 0);

      // One dispatch per cascade tile (2x2 tiles of 1024 in the 2048 atlas).
      constexpr float tileSize = static_cast<float>(SHADOW_MAP_SIZE) / 2.0f;
      for (uint32 cascade = 0; cascade < SUN_CASCADE_COUNT; ++cascade)
      {
        auto state = createMeshletState(pass, shadowFramebuffer, pass.meshletPipeline());
        state.indirectParams = pass.resourceManager().bufferHandle(EBufferInstance::MeshletDrawArgs);
        state.addBindingSet(pass.resourceManager().bindlessTextureTable());

        const float minX = static_cast<float>(cascade % 2) * tileSize;
        const float minY = static_cast<float>(cascade / 2) * tileSize;
        const nvrhi::Viewport viewport{minX, minX + tileSize, minY, minY + tileSize, 0.0f, 1.0f};
        state.viewport.viewports[0]    = viewport;
        state.viewport.scissorRects[0] = nvrhi::Rect{viewport};
        cmdList->setMeshletState(state);

        const CascadePushConstants push{0, VIEW_KIND_SUN_CASCADE, cascade};
        cmdList->setPushConstants(&push, sizeof(push));
        cmdList->dispatchMeshIndirect(0, 1);
      }
    };

    // Backface rejection stays off like in the scene passes (double-sided materials);
    // the shared depth pixel shader exports color, so writes stay masked.
    nvrhi::RenderState renderState{};
    renderState.rasterState.cullMode                  = nvrhi::RasterCullMode::None;
    renderState.depthStencilState.depthTestEnable     = true;
    renderState.depthStencilState.depthWriteEnable    = true;
    renderState.depthStencilState.depthFunc           = nvrhi::ComparisonFunc::Less;
    renderState.blendState.targets[0].colorWriteMask  = static_cast<nvrhi::ColorMask>(0);

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc), std::move(renderState)));
  }
}

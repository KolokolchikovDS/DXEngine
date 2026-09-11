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
    // Push constants mirror MeshletDepth.hlsl: draw list index + view selector
    // (0 = culling camera, 1 = sun shadow camera).
    struct ShadowPushConstants
    {
      uint32 drawListIndex = 0;
      uint32 viewIndex     = 1;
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
            .addResource(pushConstantsDesc(sizeof(ShadowPushConstants)))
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

      auto* shadowFramebuffer = pass.resourceManager().sunShadowFramebuffer();
      nvrhi::utils::ClearDepthStencilAttachment(cmdList, shadowFramebuffer, 1.0f, 0);

      auto state = createMeshletState(pass, shadowFramebuffer, pass.meshletPipeline());
      state.indirectParams = pass.resourceManager().bufferHandle(EBufferInstance::MeshletDrawArgs);
      state.addBindingSet(pass.resourceManager().bindlessTextureTable());
      cmdList->setMeshletState(state);

      constexpr ShadowPushConstants push{};
      cmdList->setPushConstants(&push, sizeof(push));
      cmdList->dispatchMeshIndirect(0, 1);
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

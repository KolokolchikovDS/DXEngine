module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.RtAOPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;
import Engine.Graphics.RtScene;
import Engine.Graphics.Rtxdi;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;


namespace gfx
{
  namespace
  {
    constexpr uint32 c_groupSize = 8;
    // The pass writes one texel per two by two block of the render target.
    constexpr uint32 c_blockSize = 2;
  }

  // Ray traced ambient occlusion: a pair of short rays per half resolution pixel out of the surfaces
  // the geometry pass stored. The deferred shading multiplies its ambient by the share that found
  // nothing, so the result lands exactly where the screen space estimate it replaces used to.
  // The filter that follows the trace: sixteen rays a texel read as sixteen steps, and this term scales
  // the whole indirect light, so the grain has to go before the shading multiplies anything by it.
  // At half resolution the same five by five filter costs a quarter of what it would at full res.
  export void registerRtAODenoisePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph, const CRtxdiManager& rtxdi)
  {
    constexpr auto denoisePassInstance = ERenderPassInstance::RtAODenoise;

    CRenderPassDesc denoiseDesc{denoisePassInstance, ERenderPassType::Compute, "RtAODenoise"};
    denoiseDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
               .addResource(textureSrvDesc(ETextureInstance::RtAO))
               .addResource(textureSrvDesc(ETextureInstance::GBuffer1))
               .addResource(textureSrvDesc(ETextureInstance::SceneDepth))
               .addResource(textureSrvDesc(ETextureInstance::RtAOHistory))
               .addResource(samplerDesc(ESamplerInstance::LinearClamp))
               .addResource(textureUavDesc(ETextureInstance::RtAODenoised));

    PassExecuteFunction denoiseFunc = [&rtxdi](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (!context.rtAOEnabled || rtxdi.renderWidth() == 0)
        return;

      auto state = createComputeState(pass);
      cmdList->setComputeState(state);

      const uint32 width  = (rtxdi.renderWidth() + c_blockSize - 1) / c_blockSize;
      const uint32 height = (rtxdi.renderHeight() + c_blockSize - 1) / c_blockSize;
      cmdList->dispatch((width + c_groupSize - 1) / c_groupSize, (height + c_groupSize - 1) / c_groupSize, 1);
    };

    frameGraph.addPass(denoisePassInstance, builder.buildRenderPass(std::move(denoiseDesc), std::move(denoiseFunc)));

    // And the history itself, from the filtered result: the denoise reads the history, so it cannot be
    // the pass that writes it, and one step of copying is the whole cost of separating the two.
    constexpr auto commitPassInstance = ERenderPassInstance::RtAOCommit;

    CRenderPassDesc commitDesc{commitPassInstance, ERenderPassType::Compute, "RtAOCommit"};
    commitDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
              .addResource(textureSrvDesc(ETextureInstance::RtAODenoised))
              .addResource(textureSrvDesc(ETextureInstance::SceneDepth))
              .addResource(textureUavDesc(ETextureInstance::RtAOHistory));

    PassExecuteFunction commitFunc = [&rtxdi](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (!context.rtAOEnabled || rtxdi.renderWidth() == 0)
        return;

      auto state = createComputeState(pass);
      cmdList->setComputeState(state);

      const uint32 width  = (rtxdi.renderWidth() + c_blockSize - 1) / c_blockSize;
      const uint32 height = (rtxdi.renderHeight() + c_blockSize - 1) / c_blockSize;
      cmdList->dispatch((width + c_groupSize - 1) / c_groupSize, (height + c_groupSize - 1) / c_groupSize, 1);
    };

    frameGraph.addPass(commitPassInstance, builder.buildRenderPass(std::move(commitDesc), std::move(commitFunc)));
  }

  export void registerRtAOPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph, const CRtScene& rtScene,
                               const CRtxdiManager& rtxdi)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::RtAO;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "RtAO"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(textureSrvDesc(ETextureInstance::GBuffer0))
            .addResource(textureSrvDesc(ETextureInstance::GBuffer1))
            .addResource(textureSrvDesc(ETextureInstance::SceneDepth))
            .addResource(accelStructSrvDesc(EAccelStructInstance::SceneTlas))
            .addResource(samplerDesc(ESamplerInstance::LinearClamp))
            .addResource(samplerDesc(ESamplerInstance::PointClamp))
            .addResource(textureUavDesc(ETextureInstance::RtAO));

    PassExecuteFunction execFunc = [&rtScene, &rtxdi](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (!context.rtAOEnabled || !rtScene.valid() || rtxdi.renderWidth() == 0)
        return;

      // Once a run: an occlusion term whose toggle does nothing is nearly always a pass that never
      // dispatched, and this line is what separates that from a term that dispatched and wrote nothing.
      static bool s_dispatched = false;
      if (!s_dispatched)
      {
        s_dispatched = true;
        logInfo("RtAO: the occlusion pass dispatches at ", (rtxdi.renderWidth() + 1) / 2, " x ", (rtxdi.renderHeight() + 1) / 2);
      }

      auto state = createComputeState(pass);
      cmdList->setComputeState(state);

      const uint32 width       = (rtxdi.renderWidth() + c_blockSize - 1) / c_blockSize;
      const uint32 height      = (rtxdi.renderHeight() + c_blockSize - 1) / c_blockSize;
      const uint32 groupCountX = (width + c_groupSize - 1) / c_groupSize;
      const uint32 groupCountY = (height + c_groupSize - 1) / c_groupSize;
      cmdList->dispatch(groupCountX, groupCountY, 1);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}

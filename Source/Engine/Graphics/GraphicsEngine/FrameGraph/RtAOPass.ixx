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

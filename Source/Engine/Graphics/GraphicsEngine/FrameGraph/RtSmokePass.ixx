module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.RtSmokePassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;
import Engine.Graphics.RtScene;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  namespace
  {
    constexpr uint32 c_groupSize = 8;
  }

  // Debug view of the ray tracing foundation: one primary ray per pixel against the scene's top
  // level acceleration structure, coloured by how far the ray travelled and what it hit. It runs in
  // its own render mode only, so a frame that is not looking at it pays nothing for it.
  export void registerRtSmokePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph, const CRtScene& rtScene)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::RtSmoke;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "RtSmoke"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(accelStructSrvDesc(EAccelStructInstance::SceneTlas))
            .addResource(textureSrvDesc(ETextureInstance::SceneDepth))
            .addResource(samplerDesc(ESamplerInstance::PointClamp))
            .addResource(textureUavDesc(ETextureInstance::RtDebug));

    PassExecuteFunction execFunc = [&rtScene](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (context.renderMode != RENDER_MODE_RT_DEBUG || !rtScene.valid())
        return;

      cmdList->setComputeState(createComputeState(pass));

      const auto target = pass.resourceManager().textureHandle(ETextureInstance::RtDebug);
      CHECK(target != nullptr)
      const auto& desc = target->getDesc();
      const uint32 groupCountX = (desc.width + c_groupSize - 1) / c_groupSize;
      const uint32 groupCountY = (desc.height + c_groupSize - 1) / c_groupSize;
      cmdList->dispatch(groupCountX, groupCountY);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}

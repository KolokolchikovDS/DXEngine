module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.RtShadowPassRegistry;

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

  // The sun shadow source of the ray traced lighting path: one ray per pixel from the surface the
  // geometry pass stored towards the sun, alpha testing the hits the way the rasterizer would. The
  // deferred shading of the same frame reads the factor it leaves; the cascade and local shadow passes
  // keep rendering alongside it for the forward transparents, which shade with their own surface.
  export void registerRtShadowPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph, const CRtScene& rtScene)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::RtShadow;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "RtShadow"};
    passDesc.setUseBindlessTextures(true)
            .addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(accelStructSrvDesc(EAccelStructInstance::SceneTlas))
            .addResource(textureSrvDesc(ETextureInstance::SceneDepth))
            .addResource(textureSrvDesc(ETextureInstance::GBuffer1))
            .addResource(textureSrvDesc(ETextureInstance::GBuffer2))
            .addResource(structuredBufferSrvDesc(EBufferInstance::Materials))
            .addResource(structuredBufferSrvDesc(EBufferInstance::RtInstanceData))
            .addResource(rawBufferSrvDesc(EBufferInstance::RtVertexData))
            .addResource(rawBufferSrvDesc(EBufferInstance::RtIndexData))
            .addResource(samplerDesc(ESamplerInstance::AnisotropicWrap))
            .addResource(samplerDesc(ESamplerInstance::LinearClamp))
            .addResource(samplerDesc(ESamplerInstance::PointWrap))
            .addResource(samplerDesc(ESamplerInstance::PointClamp))
            .addResource(textureUavDesc(ETextureInstance::RtShadow));

    PassExecuteFunction execFunc = [&rtScene](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (!context.rtShadowsEnabled || !rtScene.valid())
        return;


      auto state = createComputeState(pass);
      // The alpha test of a hit samples the material texture through the bindless table, and the table
      // is only bound when the draw adds it: without the set every sample reads a null descriptor.
      state.addBindingSet(pass.resourceManager().bindlessTextureTable());
      cmdList->setComputeState(state);

      const auto target = pass.resourceManager().textureHandle(ETextureInstance::RtShadow);
      CHECK(target != nullptr)
      const auto& desc = target->getDesc();
      const uint32 groupCountX = (desc.width + c_groupSize - 1) / c_groupSize;
      const uint32 groupCountY = (desc.height + c_groupSize - 1) / c_groupSize;
      cmdList->dispatch(groupCountX, groupCountY);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}

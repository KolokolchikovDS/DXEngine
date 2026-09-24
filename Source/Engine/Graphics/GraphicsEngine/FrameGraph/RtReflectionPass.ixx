module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.RtReflectionPassRegistry;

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

  // Ray traced specular reflections: one ray per half resolution pixel from the surfaces the geometry
  // pass stored, shaded with the frame's own light. The deferred shading reads the result where it is
  // valid and takes the environment cube's prefiltered specular back out over the same weight, so the
  // swap is energy neutral (see tracedSpecularAmbient there).
  //
  // The dispatch is sized from the render size the resampling context carries: both are the size the
  // frame renders at, and this pass runs inside the same ray traced path.
  export void registerRtReflectionPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph, const CRtScene& rtScene,
                                       const CRtxdiManager& rtxdi)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::RtReflection;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "RtReflection"};
    passDesc.setUseBindlessTextures(true)
            .addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(textureSrvDesc(ETextureInstance::GBuffer0))
            .addResource(textureSrvDesc(ETextureInstance::GBuffer1))
            .addResource(textureSrvDesc(ETextureInstance::GBuffer2))
            .addResource(textureSrvDesc(ETextureInstance::SceneDepth))
            .addResource(structuredBufferSrvDesc(EBufferInstance::Materials))
            .addResource(accelStructSrvDesc(EAccelStructInstance::SceneTlas))
            .addResource(structuredBufferSrvDesc(EBufferInstance::RtInstanceData))
            .addResource(rawBufferSrvDesc(EBufferInstance::RtVertexData))
            .addResource(rawBufferSrvDesc(EBufferInstance::RtIndexData))
            .addResource(textureSrvDesc(ETextureInstance::EnvironmentRadiance))
            .addResource(textureSrvDesc(ETextureInstance::CloudShadowMap))
            .addResource(textureSrvDesc(ETextureInstance::AtmosphereTransmittance))
            .addResource(samplerDesc(ESamplerInstance::AnisotropicWrap))
            .addResource(samplerDesc(ESamplerInstance::LinearClamp))
            .addResource(samplerDesc(ESamplerInstance::PointWrap))
            .addResource(samplerDesc(ESamplerInstance::PointClamp))
            .addResource(textureUavDesc(ETextureInstance::RtReflection));

    PassExecuteFunction execFunc = [&rtScene, &rtxdi](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (!context.rtReflectionsEnabled || !rtScene.valid() || rtxdi.renderWidth() == 0)
        return;

      auto state = createComputeState(pass);
      // A hit samples its material's base colour through the bindless table, so the dispatch has to bind
      // it: without the set every texture sample reads a null descriptor.
      state.addBindingSet(pass.resourceManager().bindlessTextureTable());
      cmdList->setComputeState(state);

      const uint32 width      = (rtxdi.renderWidth() + c_blockSize - 1) / c_blockSize;
      const uint32 height     = (rtxdi.renderHeight() + c_blockSize - 1) / c_blockSize;
      const uint32 groupCountX = (width + c_groupSize - 1) / c_groupSize;
      const uint32 groupCountY = (height + c_groupSize - 1) / c_groupSize;
      cmdList->dispatch(groupCountX, groupCountY, 1);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}

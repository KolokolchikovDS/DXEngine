module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Shared/EngineSettings.h>
#include <Core/CheckMacros.h>
#include <algorithm>
export module Engine.Graphics.EnvironmentBakePassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;

namespace gfx
{
  namespace
  {
    constexpr uint32 c_groupSize = 8;

    bool bakePending(const RenderFrameContext& context)
    {
      return context.environmentBakePending;
    }

    uint32 cubeFaceSize(const CRenderPass& pass, ETextureInstance instance)
    {
      const auto texture = pass.resourceManager().textureHandle(instance);
      CHECK(texture != nullptr)
      return texture->getDesc().width;
    }

    void dispatchFaces(const CRenderPass& pass, nvrhi::CommandListHandle cmdList, uint32 faceSize, const void* pushData, uint32 pushSize)
    {
      auto state = createComputeState(pass);
      if (pass.passDesc().useBindlessTextures())
        state.addBindingSet(pass.resourceManager().bindlessTextureTable());
      cmdList->setComputeState(state);

      if (pushData)
        cmdList->setPushConstants(pushData, pushSize);

      const uint32 groups = (faceSize + c_groupSize - 1) / c_groupSize;
      cmdList->dispatch(groups, groups, 6);
    }

    // Sky tables -> base cube (mip 0) + radiance level 0.
    void registerEnvironmentCubePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
    {
      CRenderPassDesc passDesc{ERenderPassInstance::EnvironmentBake, ERenderPassType::Compute, "EnvironmentCube"};
      passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
              .addResource(textureSrvDesc(ETextureInstance::AtmosphereTransmittance))
              .addResource(textureSrvDesc(ETextureInstance::AtmosphereMultiScattering))
              .addResource(textureSrvDesc(ETextureInstance::AtmosphereSkyView))
              .addResource(textureSrvDesc(ETextureInstance::CloudNoiseShape))
              .addResource(textureSrvDesc(ETextureInstance::CloudNoiseDetail))
              .addResource(textureSrvDesc(ETextureInstance::CloudWeatherMap))
              .addResource(samplerDesc(ESamplerInstance::LinearClamp))
              .addResource(samplerDesc(ESamplerInstance::LinearWrap))
              .addResource(textureUavMipDesc(ETextureInstance::EnvironmentBase, 0, 6))
              .addResource(textureUavMipDesc(ETextureInstance::EnvironmentRadiance, 0, 6));

      PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
      {
        if (!bakePending(context))
          return;

        const uint32 faceSize = cubeFaceSize(pass, ETextureInstance::EnvironmentBase);
        logInfo("Baking environment cubemaps: procedural sky, ", faceSize, " px faces, ",
                ENVIRONMENT_CUBE_MIPS, " radiance mips, ", ENVIRONMENT_PREFILTER_SAMPLES, " prefilter samples");
        dispatchFaces(pass, cmdList, faceSize, nullptr, 0);
      };

      frameGraph.addPass(ERenderPassInstance::EnvironmentBake, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
    }


    // One pass per radiance mip: GGX importance sampling of the base cube at that roughness.
    void registerEnvironmentPrefilterPasses(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
    {
      for (uint32 mip = 1; mip < ENVIRONMENT_CUBE_MIPS; ++mip)
      {
        CRenderPassDesc passDesc{ERenderPassInstance::EnvironmentBake, ERenderPassType::Compute, "EnvironmentPrefilter"};
        passDesc.addResource(pushConstantsDesc(sizeof(uint32) * 2))
                .addResource(textureSrvDesc(ETextureInstance::EnvironmentBase))
                .addResource(textureUavMipDesc(ETextureInstance::EnvironmentRadiance, mip, 6))
                .addResource(samplerDesc(ESamplerInstance::LinearWrap));

        PassExecuteFunction execFunc = [mip](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
        {
          if (!bakePending(context))
            return;

          const uint32 constants[2] = {mip, 0};
          const uint32 faceSize     = std::max(1u, cubeFaceSize(pass, ETextureInstance::EnvironmentRadiance) >> mip);
          dispatchFaces(pass, cmdList, faceSize, constants, sizeof(constants));
        };

        frameGraph.addPass(ERenderPassInstance::EnvironmentBake, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
      }
    }

    // Cosine convolution of the base cube into the irradiance cube.
    void registerEnvironmentIrradiancePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
    {
      CRenderPassDesc passDesc{ERenderPassInstance::EnvironmentBake, ERenderPassType::Compute, "EnvironmentIrradiance"};
      passDesc.addResource(textureSrvDesc(ETextureInstance::EnvironmentBase))
              .addResource(textureUavMipDesc(ETextureInstance::EnvironmentIrradiance, 0, 6))
              .addResource(samplerDesc(ESamplerInstance::LinearWrap));

      PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
      {
        if (!bakePending(context))
          return;

        dispatchFaces(pass, cmdList, cubeFaceSize(pass, ETextureInstance::EnvironmentIrradiance), nullptr, 0);
      };

      frameGraph.addPass(ERenderPassInstance::EnvironmentBake, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
    }
  }

  export void registerEnvironmentBakePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    registerEnvironmentCubePass(builder, frameGraph);
    registerEnvironmentPrefilterPasses(builder, frameGraph);
    registerEnvironmentIrradiancePass(builder, frameGraph);
  }
}

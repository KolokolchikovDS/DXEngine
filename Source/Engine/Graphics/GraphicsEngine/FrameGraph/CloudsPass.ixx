module;
#include <nvrhi/nvrhi.h>
#include <Shared/EngineSettings.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.CloudsPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;

namespace gfx
{
  namespace
  {
    // Group sizes of the generation shaders and of the march.
    constexpr uint32 c_noiseGroupSize   = 4;
    constexpr uint32 c_weatherGroupSize = 8;
    constexpr uint32 c_marchGroupSize   = 8;

    constexpr uint32 groupCount(uint32 size, uint32 groupSize)
    {
      return (size + groupSize - 1) / groupSize;
    }
  }

  // The cloud field is procedural: the base shape, the detail noise and the weather map are
  // generated on the GPU, like the atmosphere tables and for the same reason - there is no asset
  // to load, and the field only changes when its settings do. The passes are registered
  // unconditionally and early out on the flag, so they run on the first frame alone.
  export void registerCloudNoisePasses(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    {
      CRenderPassDesc passDesc{ERenderPassInstance::CloudNoise, ERenderPassType::Compute, "CloudNoiseShape"};
      passDesc.addResource(textureUavDesc(ETextureInstance::CloudNoiseShape));

      PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
      {
        if (!context.cloudNoisePending)
          return;

        logInfo("Generating the cloud base shape noise: ", CLOUDS_NOISE_SHAPE_SIZE, "^3 texels, Perlin-Worley with ",
                CLOUDS_NOISE_SHAPE_SIZE, "-cell cell noise fbm");

        const uint32 groups = groupCount(CLOUDS_NOISE_SHAPE_SIZE, c_noiseGroupSize);
        cmdList->setComputeState(createComputeState(pass));
        cmdList->dispatch(groups, groups, groups);
      };

      frameGraph.addPass(ERenderPassInstance::CloudNoise, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
    }

    {
      CRenderPassDesc passDesc{ERenderPassInstance::CloudNoise, ERenderPassType::Compute, "CloudNoiseDetail"};
      passDesc.addResource(textureUavDesc(ETextureInstance::CloudNoiseDetail));

      PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
      {
        if (!context.cloudNoisePending)
          return;

        logInfo("Generating the cloud detail noise: ", CLOUDS_NOISE_DETAIL_SIZE, "^3 texels");

        const uint32 groups = groupCount(CLOUDS_NOISE_DETAIL_SIZE, c_noiseGroupSize);
        cmdList->setComputeState(createComputeState(pass));
        cmdList->dispatch(groups, groups, groups);
      };

      frameGraph.addPass(ERenderPassInstance::CloudNoise, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
    }

    {
      CRenderPassDesc passDesc{ERenderPassInstance::CloudNoise, ERenderPassType::Compute, "CloudWeather"};
      passDesc.addResource(textureUavDesc(ETextureInstance::CloudWeatherMap));

      PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
      {
        if (!context.cloudNoisePending)
          return;

        logInfo("Generating the cloud weather map: ", CLOUDS_WEATHER_MAP_SIZE, "x", CLOUDS_WEATHER_MAP_SIZE,
                " texels, coverage, cloud type and their fine variation");

        const uint32 groups = groupCount(CLOUDS_WEATHER_MAP_SIZE, c_weatherGroupSize);
        cmdList->setComputeState(createComputeState(pass));
        cmdList->dispatch(groups, groups, 1);
      };

      frameGraph.addPass(ERenderPassInstance::CloudNoise, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
    }
  }

  // The march over the layer the camera looks at, one thread per pixel of the cloud buffer. It runs
  // after the early opaque pass - whose depth cuts the ray off at the geometry - and before the sky
  // background, which composites what it leaves behind.
  export void registerCloudsPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    // t0 transmittance, t1 multiple scattering (which Atmosphere.hlsli declares on its own), then
    // the depth, the three generated cloud fields and the samplers, in the order the shader has them.
    CRenderPassDesc passDesc{ERenderPassInstance::Clouds, ERenderPassType::Compute, "Clouds"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(textureSrvDesc(ETextureInstance::AtmosphereTransmittance))
            .addResource(textureSrvDesc(ETextureInstance::AtmosphereMultiScattering))
            .addResource(textureSrvDesc(ETextureInstance::SceneDepth))
            .addResource(textureSrvDesc(ETextureInstance::CloudNoiseShape))
            .addResource(textureSrvDesc(ETextureInstance::CloudNoiseDetail))
            .addResource(textureSrvDesc(ETextureInstance::CloudWeatherMap))
            .addResource(samplerDesc(ESamplerInstance::LinearClamp))
            .addResource(samplerDesc(ESamplerInstance::PointClamp))
            .addResource(samplerDesc(ESamplerInstance::LinearWrap))
            .addResource(textureUavDesc(ETextureInstance::CloudsColor));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext&)
    {
      const auto texture = pass.resourceManager().textureHandle(ETextureInstance::CloudsColor);
      CHECK(texture != nullptr)
      const auto& desc = texture->getDesc();

      cmdList->setComputeState(createComputeState(pass));
      cmdList->dispatch(groupCount(desc.width, c_marchGroupSize), groupCount(desc.height, c_marchGroupSize), 1);
    };

    frameGraph.addPass(ERenderPassInstance::Clouds, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}

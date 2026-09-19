module;
#include <nvrhi/nvrhi.h>
#include <Shared/EngineSettings.h>
export module Engine.Graphics.CloudsPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;

namespace gfx
{
  namespace
  {
    // Group sizes of the generation shaders.
    constexpr uint32 c_noiseGroupSize   = 4;
    constexpr uint32 c_weatherGroupSize = 8;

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
}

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
    // Group sizes of the generation shaders, the shadow map and the march.
    constexpr uint32 c_noiseGroupSize   = 4;
    constexpr uint32 c_weatherGroupSize = 8;
    constexpr uint32 c_shadowGroupSize  = 8;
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

  // The shadow the layer casts on the ground: every texel of the map walks the layer along the sun
  // from where the light enters it down to the ground of that spot, and what it writes is what the
  // light has left. It runs every frame - the map follows the camera - and before anything that
  // shades with it.
  export void registerCloudShadowPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    CRenderPassDesc passDesc{ERenderPassInstance::CloudShadow, ERenderPassType::Compute, "CloudShadow"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(textureSrvDesc(ETextureInstance::CloudNoiseShape))
            .addResource(textureSrvDesc(ETextureInstance::CloudNoiseDetail))
            .addResource(textureSrvDesc(ETextureInstance::CloudWeatherMap))
            .addResource(samplerDesc(ESamplerInstance::LinearWrap))
            .addResource(textureUavDesc(ETextureInstance::CloudShadowMap));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext&)
    {
      const auto texture = pass.resourceManager().textureHandle(ETextureInstance::CloudShadowMap);
      CHECK(texture != nullptr)
      const auto& desc = texture->getDesc();

      cmdList->setComputeState(createComputeState(pass));
      cmdList->dispatch(groupCount(desc.width, c_shadowGroupSize), groupCount(desc.height, c_shadowGroupSize), 1);
    };

    frameGraph.addPass(ERenderPassInstance::CloudShadow, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }

  // The march over the layer the camera looks at, one thread per pixel of the cloud buffer. It runs
  // after the early opaque pass - whose depth cuts the ray off at the geometry - and before the sky
  // background, which composites what it leaves behind. What it writes is blended with the buffer
  // the previous frames accumulated (CloudsHistory), and a pass right after it turns the result
  // into the history of the next frame.
  export void registerCloudsPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    // b0 the frame data, b1 the two numbers the march needs that are not in it: the frame index the
    // dithering walks along and whether the accumulated buffer holds anything. t0 transmittance,
    // t1 multiple scattering (which Atmosphere.hlsli declares on its own), then the depth, the three
    // generated cloud fields, the history and the samplers, in the order the shader has them.
    CRenderPassDesc passDesc{ERenderPassInstance::Clouds, ERenderPassType::Compute, "Clouds"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(pushConstantsDesc(sizeof(uint32) * 2))
            .addResource(textureSrvDesc(ETextureInstance::AtmosphereTransmittance))
            .addResource(textureSrvDesc(ETextureInstance::AtmosphereMultiScattering))
            .addResource(textureSrvDesc(ETextureInstance::SceneDepth))
            .addResource(textureSrvDesc(ETextureInstance::CloudNoiseShape))
            .addResource(textureSrvDesc(ETextureInstance::CloudNoiseDetail))
            .addResource(textureSrvDesc(ETextureInstance::CloudWeatherMap))
            .addResource(textureSrvDesc(ETextureInstance::CloudsHistory))
            .addResource(samplerDesc(ESamplerInstance::LinearClamp))
            .addResource(samplerDesc(ESamplerInstance::PointClamp))
            .addResource(samplerDesc(ESamplerInstance::LinearWrap))
            .addResource(textureUavDesc(ETextureInstance::CloudsColor));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      const auto texture = pass.resourceManager().textureHandle(ETextureInstance::CloudsColor);
      CHECK(texture != nullptr)
      const auto& desc = texture->getDesc();

      const uint32 constants[2] = {static_cast<uint32>(context.counts.frameIndex), context.cloudHistoryValid ? 1u : 0u};

      cmdList->setComputeState(createComputeState(pass));
      cmdList->setPushConstants(constants, sizeof(constants));
      cmdList->dispatch(groupCount(desc.width, c_marchGroupSize), groupCount(desc.height, c_marchGroupSize), 1);
    };

    frameGraph.addPass(ERenderPassInstance::Clouds, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }

  // The history the next frame blends against: a copy of what the march just resolved. A pixel whose
  // ray met no cloud at all holds the identity, so a cloud that leaves the picture takes exactly one
  // frame to leave the accumulation with it.
  export void registerCloudsHistoryCopyPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    CRenderPassDesc passDesc{ERenderPassInstance::Clouds, ERenderPassType::None, "CloudsHistoryCopy"};

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext&)
    {
      const auto resolved = pass.resourceManager().textureHandle(ETextureInstance::CloudsColor);
      const auto history  = pass.resourceManager().textureHandle(ETextureInstance::CloudsHistory);
      CHECK(resolved != nullptr && history != nullptr)

      cmdList->copyTexture(history, nvrhi::TextureSlice{}, resolved, nvrhi::TextureSlice{});
    };

    frameGraph.addPass(ERenderPassInstance::Clouds, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}

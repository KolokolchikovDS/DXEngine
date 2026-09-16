module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Shared/EngineSettings.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.AtmospherePassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;

namespace gfx
{
  namespace
  {
    constexpr uint32 c_groupSize = 8;

    constexpr uint32 groupCount(uint32 size)
    {
      return (size + c_groupSize - 1) / c_groupSize;
    }

    // Transmittance of the atmosphere per (height, view zenith cosine): how much sunlight
    // survives the trip through the medium. It depends on the atmosphere alone, so it is built
    // once per run and everything that marches the atmosphere reads it.
    void registerTransmittancePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
    {
      CRenderPassDesc passDesc{ERenderPassInstance::AtmosphereLuts, ERenderPassType::Compute, "AtmosphereTransmittance"};
      passDesc.addResource(textureUavDesc(ETextureInstance::AtmosphereTransmittance));

      PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
      {
        if (!context.atmosphereLutsPending)
          return;

        logInfo("Building the atmosphere transmittance table: ",
                ATMOSPHERE_TRANSMITTANCE_LUT_WIDTH, "x", ATMOSPHERE_TRANSMITTANCE_LUT_HEIGHT,
                " texels, ", ATMOSPHERE_TRANSMITTANCE_SAMPLES, " samples per texel");

        cmdList->setComputeState(createComputeState(pass));
        cmdList->dispatch(groupCount(ATMOSPHERE_TRANSMITTANCE_LUT_WIDTH), groupCount(ATMOSPHERE_TRANSMITTANCE_LUT_HEIGHT), 1);
      };

      frameGraph.addPass(ERenderPassInstance::AtmosphereLuts, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
    }

    // Light that scattered more than once, per (sun zenith cosine, altitude). Like the
    // transmittance table it only depends on the atmosphere parameters, but it is the expensive
    // one: the sphere integral covers every sun angle in a single build.
    void registerMultiScatteringPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
    {
      CRenderPassDesc passDesc{ERenderPassInstance::AtmosphereLuts, ERenderPassType::Compute, "AtmosphereMultiScattering"};
      passDesc.addResource(textureSrvDesc(ETextureInstance::AtmosphereTransmittance))
              .addResource(samplerDesc(ESamplerInstance::LinearClamp))
              .addResource(textureUavDesc(ETextureInstance::AtmosphereMultiScattering));

      PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
      {
        if (!context.atmosphereLutsPending)
          return;

        constexpr uint32 directionCount = ATMOSPHERE_MULTI_SCATTERING_SQRT_DIRECTIONS * ATMOSPHERE_MULTI_SCATTERING_SQRT_DIRECTIONS;
        logInfo("Building the atmosphere multiple scattering table: ",
                ATMOSPHERE_MULTI_SCATTERING_LUT_SIZE, "x", ATMOSPHERE_MULTI_SCATTERING_LUT_SIZE,
                " texels, ", directionCount, " directions x ", ATMOSPHERE_MULTI_SCATTERING_SAMPLES, " samples");

        cmdList->setComputeState(createComputeState(pass));
        cmdList->dispatch(groupCount(ATMOSPHERE_MULTI_SCATTERING_LUT_SIZE), groupCount(ATMOSPHERE_MULTI_SCATTERING_LUT_SIZE), 1);
      };

      frameGraph.addPass(ERenderPassInstance::AtmosphereLuts, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
    }

    // Per frame sky table: the distant sky as seen from the current camera altitude and sun. The
    // background pass samples it per pixel, so unlike the two tables above it is rebuilt every
    // frame - the camera and the sun both move.
    void registerSkyViewPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
    {
      CRenderPassDesc passDesc{ERenderPassInstance::AtmosphereLuts, ERenderPassType::Compute, "AtmosphereSkyView"};
      passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
              .addResource(textureSrvDesc(ETextureInstance::AtmosphereTransmittance))
              .addResource(textureSrvDesc(ETextureInstance::AtmosphereMultiScattering))
              .addResource(samplerDesc(ESamplerInstance::LinearClamp))
              .addResource(textureUavDesc(ETextureInstance::AtmosphereSkyView));

      PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext&)
      {
        cmdList->setComputeState(createComputeState(pass));
        cmdList->dispatch(groupCount(ATMOSPHERE_SKY_VIEW_LUT_WIDTH), groupCount(ATMOSPHERE_SKY_VIEW_LUT_HEIGHT), 1);
      };

      frameGraph.addPass(ERenderPassInstance::AtmosphereLuts, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
    }
  }

  export void registerAtmospherePasses(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    registerTransmittancePass(builder, frameGraph);
    registerMultiScatteringPass(builder, frameGraph);
    registerSkyViewPass(builder, frameGraph);
  }
}

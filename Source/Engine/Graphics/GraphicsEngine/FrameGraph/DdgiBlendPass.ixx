module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Shared/EngineSettings.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.DdgiBlendPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;
import Engine.Graphics.Ddgi;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  // The two halves of the DDGI update, both the SDK's own blending kernel: one dispatch per probe turns
  // the ray data the probe trace left into the probe's own atlas texels and evens them out over the
  // border it shares with its neighbours, first for the irradiance and then for the distances the
  // shading biases its lookups by.
  export void registerDdgiBlendPasses(const CRenderPassBuilder& builder, CFrameGraph& frameGraph, CDdgiManager& ddgi)
  {
    constexpr auto irradianceInstance = ERenderPassInstance::DdgiBlendIrradiance;

    CRenderPassDesc irradianceDesc{irradianceInstance, ERenderPassType::Compute, "DdgiBlendIrradiance"};
    irradianceDesc.addResource(constantBufferDesc(EBufferInstance::DdgiConstants))
        .addResource(structuredBufferSrvDesc(EBufferInstance::DdgiVolumes))
        .addResource(textureUavDesc(ETextureInstance::DdgiProbeRayData))
        .addResource(textureUavDesc(ETextureInstance::DdgiIrradiance))
        .addResource(textureUavDesc(ETextureInstance::DdgiProbeData))
        .addResource(textureUavDesc(ETextureInstance::DdgiProbeVariability));

    PassExecuteFunction irradianceExec = [&ddgi](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext&)
    {
      if (!ddgi.enabled())
        return;

      auto state = createComputeState(pass);
      cmdList->setComputeState(state);
      // One thread group per probe: the group covers the probe's texel block and the kernel places its
      // threads from the volume's probe counts.
      cmdList->dispatch(DDGI_PROBE_COUNTS_X, DDGI_PROBE_COUNTS_Y, DDGI_PROBE_COUNTS_Z);
    };

    frameGraph.addPass(irradianceInstance, builder.buildRenderPass(std::move(irradianceDesc), std::move(irradianceExec)));

    constexpr auto distanceInstance = ERenderPassInstance::DdgiBlendDistance;

    CRenderPassDesc distanceDesc{distanceInstance, ERenderPassType::Compute, "DdgiBlendDistance"};
    distanceDesc.addResource(constantBufferDesc(EBufferInstance::DdgiConstants))
        .addResource(structuredBufferSrvDesc(EBufferInstance::DdgiVolumes))
        .addResource(textureUavDesc(ETextureInstance::DdgiProbeRayData))
        .addResource(textureUavDesc(ETextureInstance::DdgiDistance))
        .addResource(textureUavDesc(ETextureInstance::DdgiProbeData));

    PassExecuteFunction distanceExec = [&ddgi](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext&)
    {
      if (!ddgi.enabled())
        return;

      auto state = createComputeState(pass);
      cmdList->setComputeState(state);
      cmdList->dispatch(DDGI_PROBE_COUNTS_X, DDGI_PROBE_COUNTS_Y, DDGI_PROBE_COUNTS_Z);
    };

    frameGraph.addPass(distanceInstance, builder.buildRenderPass(std::move(distanceDesc), std::move(distanceExec)));
  }
}

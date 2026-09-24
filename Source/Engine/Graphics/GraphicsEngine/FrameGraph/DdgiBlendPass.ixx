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
  // The two halves of the DDGI update, both the SDK's own blending kernel - and both sized from the
  // volume's fitted grid, which is a scene's, not a setting's: one dispatch per probe turns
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
      if (!ddgi.enabled() || !ddgi.updating())
        return;

      auto state = createComputeState(pass);
      cmdList->setComputeState(state);
      // One thread group per probe, walked in the kernel's own order: it derives the probe it works on
      // from its dispatch coordinates *as atlas texel coordinates* (DDGIGetProbeIndex(uint3 texCoords,
      // probeNumTexels, ...) is the in-plane index plus the plane index - x across the atlas, y down the
      // volume's z axis, z the array slice). Dispatching the volume's own axes leaves the rows past half
      // the atlas and every slice past half the planes unwritten, and the shading then samples those
      // black probes: the ambient collapses inside the volume and the boundary of that collapse walks
      // with the camera.
      cmdList->dispatch(ddgi.countsX(), ddgi.countsZ(), ddgi.countsY());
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
      if (!ddgi.enabled() || !ddgi.updating())
        return;

      auto state = createComputeState(pass);
      cmdList->setComputeState(state);
      cmdList->dispatch(ddgi.countsX(), ddgi.countsZ(), ddgi.countsY());
    };

    frameGraph.addPass(distanceInstance, builder.buildRenderPass(std::move(distanceDesc), std::move(distanceExec)));
  }
}

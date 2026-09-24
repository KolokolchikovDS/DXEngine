module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.DdgiUpdatePassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;
import Engine.Graphics.Ddgi;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  namespace
  {
    constexpr uint32 c_groupSize = 32;
  }

  // The two per probe steps of the DDGI update that decide *where* a probe is and *whether* it is worth
  // tracing at all - both the SDK's own kernels, both one thread per probe:
  //
  //  - relocation moves a probe off the geometry it sits in (or back towards its grid position when
  //    nothing is near it) and stores the offset in the probe data texture. Every later read of a
  //    probe's world position goes through that offset - the trace starts its rays from the relocated
  //    position and the shading biases its lookups by it - so a probe that would have sampled the
  //    inside of a wall samples the street in front of it instead.
  //  - classification marks a probe inactive when it sits inside geometry or is too far from any
  //    surface to matter. Both blending kernels and the shading skip inactive probes, which is what
  //    keeps a wall's interior from lighting the street through it.
  //
  // Neither pass reads the atlases, so both sit between the trace that fills the ray data and the
  // blending that consumes both the rays and the states. They run only on the frames the volume
  // updates, like every other DDGI pass.
  export void registerDdgiUpdatePasses(const CRenderPassBuilder& builder, CFrameGraph& frameGraph, CDdgiManager& ddgi)
  {
    constexpr auto relocateInstance = ERenderPassInstance::DdgiProbeRelocate;

    CRenderPassDesc relocateDesc{relocateInstance, ERenderPassType::Compute, "DdgiRelocate"};
    relocateDesc.addResource(constantBufferDesc(EBufferInstance::DdgiConstants))
        .addResource(structuredBufferSrvDesc(EBufferInstance::DdgiVolumes))
        .addResource(textureUavDesc(ETextureInstance::DdgiProbeRayData))
        .addResource(textureUavDesc(ETextureInstance::DdgiProbeData));

    PassExecuteFunction relocateExec = [&ddgi](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext&)
    {
      if (!ddgi.enabled() || !ddgi.updating())
        return;

      auto state = createComputeState(pass);
      cmdList->setComputeState(state);
      cmdList->dispatch((ddgi.probeCount() + c_groupSize - 1) / c_groupSize, 1, 1);
    };

    frameGraph.addPass(relocateInstance, builder.buildRenderPass(std::move(relocateDesc), std::move(relocateExec)));

    constexpr auto classifyInstance = ERenderPassInstance::DdgiProbeClassify;

    CRenderPassDesc classifyDesc{classifyInstance, ERenderPassType::Compute, "DdgiClassify"};
    classifyDesc.addResource(constantBufferDesc(EBufferInstance::DdgiConstants))
        .addResource(structuredBufferSrvDesc(EBufferInstance::DdgiVolumes))
        .addResource(textureUavDesc(ETextureInstance::DdgiProbeRayData))
        .addResource(textureUavDesc(ETextureInstance::DdgiProbeData));

    PassExecuteFunction classifyExec = [&ddgi](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext&)
    {
      if (!ddgi.enabled() || !ddgi.updating())
        return;

      auto state = createComputeState(pass);
      cmdList->setComputeState(state);
      cmdList->dispatch((ddgi.probeCount() + c_groupSize - 1) / c_groupSize, 1, 1);
    };

    frameGraph.addPass(classifyInstance, builder.buildRenderPass(std::move(classifyDesc), std::move(classifyExec)));
  }
}

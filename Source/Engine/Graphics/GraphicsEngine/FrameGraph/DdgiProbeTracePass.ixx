module;
#include <bit>
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.DdgiProbeTracePassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;
import Engine.Graphics.RtScene;
import Engine.Graphics.Ddgi;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;


namespace gfx
{
  namespace
  {
    constexpr uint32 c_groupSize = 64;
  }

  // The probe trace of the DDGI volume: one thread per ray of the volume, walked as an inline ray query
  // against the same structure the ray traced lights use. Every ray lands in the volume's ray data
  // texture, which the two blending passes of the frame turn into the atlases the shading samples.
  //
  // The pass also publishes what the volume's shaders read - the root constants and the packed
  // description - because nothing else in the frame writes them and the volume is placed from the
  // camera on the frame it is rendered.
  // The second bounce: the rays that stopped on a front face take on the indirect light the volume has
  // already gathered where they stopped (see DdgiBounce.hlsl). It runs between the trace that writes the
  // rays and the update passes that consume them, and only while the volume is being filled.
  export void registerDdgiBouncePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph, CDdgiManager& ddgi)
  {
    constexpr auto bouncePassInstance = ERenderPassInstance::DdgiBounce;

    CRenderPassDesc bounceDesc{bouncePassInstance, ERenderPassType::Compute, "DdgiBounce"};
    // The SDK's volume sampling goes through the bindless table, the same way a probe hit's material does:
    // without it the pass compiles and the pipeline state refuses to create.
    bounceDesc.setUseBindlessTextures(true)
              .addResource(constantBufferDesc(EBufferInstance::DdgiConstants))
              .addResource(structuredBufferSrvDesc(EBufferInstance::DdgiVolumes))
                .addResource(textureSrvDesc(ETextureInstance::DdgiIrradiance))
              .addResource(textureSrvDesc(ETextureInstance::DdgiDistance))
              .addResource(textureSrvDesc(ETextureInstance::DdgiProbeData))
              .addResource(samplerDesc(ESamplerInstance::LinearClamp))
              .addResource(textureUavDesc(ETextureInstance::DdgiProbeRayData));

    PassExecuteFunction bounceFunc = [&ddgi](const CRenderPass& pass, nvrhi::CommandListHandle cmdList,
                                              [[maybe_unused]] const RenderFrameContext& context)
    {
      if (!ddgi.enabled() || !ddgi.updating())
        return;

      auto& resources         = pass.resourceManager();
      const size_t frameIndex = context.counts.frameIndex;

      // The description this pass reads is stated here rather than left to the trace's own write: the
      // frame graph sees both passes reading that buffer, orders nothing between them, and this one then
      // reads whatever happened to be there - including a description that says the atlases are empty.
      auto volume = ddgi.volume();
      volume.reserved.z = std::bit_cast<uint32>(context.ddgiBounceScale);

      static bool stated = false;
      if (!stated)
      {
        stated = true;
        logInfo("The second bounce pass: share ", context.ddgiBounceScale, " over ", ddgi.probeCount() * ddgi.raysPerProbe(), " rays, stated at reserved.z");
      }

      const auto constants = ddgi.buildConstants();
      resources.updateBuffer(cmdList, EBufferInstance::DdgiConstants, frameIndex, &constants, 1);
      resources.updateBuffer(cmdList, EBufferInstance::DdgiVolumes, frameIndex, &volume, 1);

      auto state = createComputeState(pass);
      state.addBindingSet(pass.resourceManager().bindlessTextureTable());
      cmdList->setComputeState(state);

      const uint32 rayCount    = ddgi.probeCount() * ddgi.raysPerProbe();
      const uint32 groupCountX = (rayCount + c_groupSize - 1) / c_groupSize;
      cmdList->dispatch(groupCountX, 1, 1);
    };

    frameGraph.addPass(bouncePassInstance, builder.buildRenderPass(std::move(bounceDesc), std::move(bounceFunc)));
  }

  export void registerDdgiProbeTracePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph, const CRtScene& rtScene, CDdgiManager& ddgi)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::DdgiProbeTrace;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "DdgiProbeTrace"};
    passDesc.setUseBindlessTextures(true)
            .addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(constantBufferDesc(EBufferInstance::DdgiConstants))
            .addResource(accelStructSrvDesc(EAccelStructInstance::SceneTlas))
            .addResource(structuredBufferSrvDesc(EBufferInstance::DdgiVolumes))
            .addResource(structuredBufferSrvDesc(EBufferInstance::Materials))
            .addResource(structuredBufferSrvDesc(EBufferInstance::RtInstanceData))
            .addResource(rawBufferSrvDesc(EBufferInstance::RtVertexData))
            .addResource(rawBufferSrvDesc(EBufferInstance::RtIndexData))
            .addResource(textureSrvDesc(ETextureInstance::EnvironmentRadiance))
            .addResource(textureSrvDesc(ETextureInstance::EnvironmentIrradiance))
            // The probe data: the offsets the relocation pass moved the probes by (see the shader).
            .addResource(textureSrvDesc(ETextureInstance::DdgiProbeData))
            // The cloud layer's shadow: a probe hit is lit by the same sun the street is.
            .addResource(textureSrvDesc(ETextureInstance::CloudShadowMap))
            .addResource(samplerDesc(ESamplerInstance::AnisotropicWrap))
            .addResource(samplerDesc(ESamplerInstance::LinearClamp))
            .addResource(samplerDesc(ESamplerInstance::PointWrap))
            .addResource(samplerDesc(ESamplerInstance::PointClamp))
            .addResource(textureUavDesc(ETextureInstance::DdgiProbeRayData));

    PassExecuteFunction execFunc = [&ddgi, &rtScene](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      // The volume is filled on a schedule rather than once a frame: the probes of a scene-fitted
      // volume are a static field's samples, and a frame that does not update them traces nothing -
      // which is what keeps a volume covering a whole scene affordable.
      if (!ddgi.enabled() || !ddgi.updating() || !rtScene.valid())
        return;

      auto& resources         = pass.resourceManager();
      const size_t frameIndex = context.counts.frameIndex;

      const auto constants = ddgi.buildConstants();
      resources.updateBuffer(cmdList, EBufferInstance::DdgiConstants, frameIndex, &constants, 1);

      const auto volume = ddgi.volume();
      resources.updateBuffer(cmdList, EBufferInstance::DdgiVolumes, frameIndex, &volume, 1);

      auto state = createComputeState(pass);
      // A hit samples its material's base color through the bindless table, so the dispatch has to bind
      // it: without the set every texture sample reads a null descriptor.
      state.addBindingSet(pass.resourceManager().bindlessTextureTable());
      cmdList->setComputeState(state);

      const uint32 rayCount    = ddgi.probeCount() * ddgi.raysPerProbe();
      const uint32 groupCountX = (rayCount + c_groupSize - 1) / c_groupSize;
      cmdList->dispatch(groupCountX, 1, 1);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}

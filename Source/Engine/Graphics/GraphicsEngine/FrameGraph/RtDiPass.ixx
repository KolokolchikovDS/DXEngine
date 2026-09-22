module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.RtDiPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;
import Engine.Graphics.Rtxdi;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  namespace
  {
    constexpr uint32 c_groupSize = 8;
  }

  // The resampled direct light of the ray traced path: one fused dispatch per frame samples the light
  // buffer for every pixel, resamples the reservoirs in space and time against the previous frame, and
  // shades the winners into the lighting target the scene shading reads. The pass also refills what it
  // samples - the frame's lights in both copies of the light buffer, the identity index mapping, the
  // resampling offsets and the constants - because the SDK's light data lives exactly where the
  // sampling reads it and nothing else in the frame writes it.
  export void registerRtDiPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph, CRtxdiManager& rtxdi)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::RtDi;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "RtDi"};
    passDesc.setUseBindlessTextures(true)
            .addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(constantBufferDesc(EBufferInstance::RtxdiConstants))
            .addResource(structuredBufferSrvDesc(EBufferInstance::RtxdiLightData))
            .addResource(structuredBufferSrvDesc(EBufferInstance::RtxdiLightIndexMapping))
            .addResource(structuredBufferSrvDesc(EBufferInstance::RtxdiNeighborOffsets))
            .addResource(textureSrvDesc(ETextureInstance::GBuffer0))
            .addResource(textureSrvDesc(ETextureInstance::GBuffer1))
            .addResource(textureSrvDesc(ETextureInstance::GBuffer2))
            .addResource(texturePrevSrvDesc(ETextureInstance::GBuffer0))
            .addResource(texturePrevSrvDesc(ETextureInstance::GBuffer1))
            .addResource(texturePrevSrvDesc(ETextureInstance::GBuffer2))
            .addResource(textureSrvDesc(ETextureInstance::SceneDepth))
            .addResource(texturePrevSrvDesc(ETextureInstance::SceneDepth))
            .addResource(textureSrvDesc(ETextureInstance::SceneMotionVectors))
            .addResource(structuredBufferSrvDesc(EBufferInstance::Materials))
            .addResource(accelStructSrvDesc(EAccelStructInstance::SceneTlas))
            .addResource(structuredBufferSrvDesc(EBufferInstance::RtInstanceData))
            .addResource(rawBufferSrvDesc(EBufferInstance::RtVertexData))
            .addResource(rawBufferSrvDesc(EBufferInstance::RtIndexData))
            .addResource(samplerDesc(ESamplerInstance::AnisotropicWrap))
            .addResource(samplerDesc(ESamplerInstance::LinearClamp))
            .addResource(samplerDesc(ESamplerInstance::PointWrap))
            .addResource(samplerDesc(ESamplerInstance::PointClamp))
            .addResource(samplerDesc(ESamplerInstance::Shadow))
            .addResource(structuredBufferUavDesc(EBufferInstance::RtxdiDiReservoirs))
            .addResource(textureUavDesc(ETextureInstance::RtDiLighting));

    PassExecuteFunction execFunc = [&rtxdi](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (!context.rtDiEnabled || !rtxdi.valid())
        return;

      auto& resources        = pass.resourceManager();
      const size_t frameIndex = context.counts.frameIndex;

      // The frame's lights go into both copies of the light buffer: the temporal resampling reads the
      // copy the frame before this one wrote, and the scene publishes the same set every frame. The
      // slots a scene with fewer lights leaves untouched stay zeroed and contribute nothing.
      const auto& lights = resources.rtxdiLights();
      CHECK(!lights.empty())
      CHECK(lights.size() <= static_cast<size_t>(rtxdi.localLightCount()) + rtxdi.infiniteLightCount())

      const auto lightBuffer = resources.bufferHandle(EBufferInstance::RtxdiLightData);
      CHECK(lightBuffer != nullptr)

      const uint64 lightsPerFrame = rtxdi.lightsPerFrame();
      const auto lightDataBytes   = static_cast<uint64>(lights.size()) * sizeof(GpuRtLightInfo);
      cmdList->writeBuffer(lightBuffer, lights.data(), lightDataBytes, 0);
      cmdList->writeBuffer(lightBuffer, lights.data(), lightDataBytes, lightsPerFrame * sizeof(GpuRtLightInfo));

      // The lights keep their indices between frames, so the mapping the SDK reads is the identity
      // offset by one - zero marks a light that does not exist in the other frame, and none does. The
      // environment slot of the buffer stays unmapped: nothing lights it.
      FVector<uint32> indexMapping(static_cast<size_t>(lights.size()));
      for (uint32 lightIndex = 0; lightIndex < indexMapping.size(); ++lightIndex)
        indexMapping[lightIndex] = lightIndex + 1;
      resources.updateBuffer(cmdList, EBufferInstance::RtxdiLightIndexMapping, frameIndex, indexMapping.data(), indexMapping.size());

      // The spatial resampling offsets are a fixed table: two normalized floats per entry.
      const auto& neighborOffsets = rtxdi.neighborOffsets();
      CHECK(!neighborOffsets.empty())
      resources.updateBuffer(cmdList, EBufferInstance::RtxdiNeighborOffsets, frameIndex, neighborOffsets.data(), neighborOffsets.size() / 2);

      const auto constants = rtxdi.buildConstants(context.nightLighting, context.rtResamplingEnabled);
      resources.updateBuffer(cmdList, EBufferInstance::RtxdiConstants, frameIndex, &constants, 1);

      auto state = createComputeState(pass);
      // The material evaluation of the shading samples textures through the bindless table, so the
      // dispatch has to bind it: without the set every texture sample reads a null descriptor.
      state.addBindingSet(pass.resourceManager().bindlessTextureTable());
      cmdList->setComputeState(state);

      const uint32 groupCountX = (rtxdi.renderWidth() + c_groupSize - 1) / c_groupSize;
      const uint32 groupCountY = (rtxdi.renderHeight() + c_groupSize - 1) / c_groupSize;
      cmdList->dispatch(groupCountX, groupCountY);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}

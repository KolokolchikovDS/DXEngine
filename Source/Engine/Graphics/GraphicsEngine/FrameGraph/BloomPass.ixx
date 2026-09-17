module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Shared/EngineSettings.h>
#include <Core/CheckMacros.h>
#include <algorithm>
export module Engine.Graphics.BloomPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;

namespace gfx
{
  namespace
  {
    constexpr uint32 c_groupSize = 8;

    // Levels of both chains: 0 is the bright pass, BLOOM_MIPS is the smallest level, which the down
    // chain writes straight into the accumulation texture.
    constexpr uint32 c_levelCount = BLOOM_MIPS + 1;

    struct DispatchSize
    {
      uint32 width  = 1;
      uint32 height = 1;
    };

    DispatchSize mipSize(const CRenderPass& pass, ETextureInstance instance, uint32 mip)
    {
      const auto texture = pass.resourceManager().textureHandle(instance);
      CHECK(texture != nullptr)
      const auto& desc = texture->getDesc();
      return DispatchSize{std::max(1u, desc.width >> mip), std::max(1u, desc.height >> mip)};
    }

    void dispatchLevel(const CRenderPass& pass, nvrhi::CommandListHandle cmdList, DispatchSize size)
    {
      auto state = createComputeState(pass);
      cmdList->setComputeState(state);
      cmdList->dispatch((size.width + c_groupSize - 1) / c_groupSize, (size.height + c_groupSize - 1) / c_groupSize);
    }

    // The bright pass feeds on the scene color, which every debug view overwrites with display
    // referred content; the tonemap ignores the pyramid in those modes as well.
    bool bloomEnabled(const RenderFrameContext& context)
    {
      return context.renderMode == RENDER_MODE_LIT || context.renderMode == RENDER_MODE_NIGHT;
    }

    // Bright pass of the HDR scene into level 0. No push constants: texture dimensions come from the
    // views, and the threshold is a compile time setting.
    void registerBloomPrefilterPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
    {
      CRenderPassDesc passDesc{ERenderPassInstance::Bloom, ERenderPassType::Compute, "BloomPrefilter"};
      passDesc.addResource(textureSrvDesc(ETextureInstance::SceneColor))
              .addResource(textureUavMipDesc(ETextureInstance::BloomDown, 0))
              .addResource(samplerDesc(ESamplerInstance::LinearClamp));

      PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
      {
        if (!bloomEnabled(context))
          return;

        dispatchLevel(pass, cmdList, mipSize(pass, ETextureInstance::BloomDown, 0));
      };

      frameGraph.addPass(ERenderPassInstance::Bloom, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
    }

    // Down chain: one 13 tap box per level. Levels 1..BLOOM_MIPS-1 stay in the down texture, the
    // smallest one lands in the accumulation texture the up chain scatters from.
    void registerBloomDownsamplePasses(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
    {
      for (uint32 mip = 1; mip < c_levelCount; ++mip)
      {
        const auto destination = mip == BLOOM_MIPS ? ETextureInstance::BloomUp : ETextureInstance::BloomDown;

        CRenderPassDesc passDesc{ERenderPassInstance::Bloom, ERenderPassType::Compute, "BloomDownsample"};
        passDesc.addResource(textureSrvMipDesc(ETextureInstance::BloomDown, mip - 1))
                .addResource(textureUavMipDesc(destination, mip))
                .addResource(samplerDesc(ESamplerInstance::LinearClamp));

        PassExecuteFunction execFunc = [destination, mip](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
        {
          if (!bloomEnabled(context))
            return;

          dispatchLevel(pass, cmdList, mipSize(pass, destination, mip));
        };

        frameGraph.addPass(ERenderPassInstance::Bloom, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
      }
    }

    // Up chain: a 3x3 tent of level i scatters into level i-1, which adds its own bright pass. Every
    // level takes part with a wider spread than the one below it, and level 0 is what the tonemap
    // reads.
    void registerBloomUpsamplePasses(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
    {
      for (uint32 mip = BLOOM_MIPS; mip >= 1; --mip)
      {
        CRenderPassDesc passDesc{ERenderPassInstance::Bloom, ERenderPassType::Compute, "BloomUpsample"};
        passDesc.addResource(textureSrvMipDesc(ETextureInstance::BloomDown, mip - 1))
                .addResource(textureSrvMipDesc(ETextureInstance::BloomUp, mip))
                .addResource(textureUavMipDesc(ETextureInstance::BloomUp, mip - 1))
                .addResource(samplerDesc(ESamplerInstance::LinearClamp));

        PassExecuteFunction execFunc = [mip](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
        {
          if (!bloomEnabled(context))
            return;

          dispatchLevel(pass, cmdList, mipSize(pass, ETextureInstance::BloomUp, mip - 1));
        };

        frameGraph.addPass(ERenderPassInstance::Bloom, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
      }
    }
  }

  export void registerBloomPasses(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    registerBloomPrefilterPass(builder, frameGraph);
    registerBloomDownsamplePasses(builder, frameGraph);
    registerBloomUpsamplePasses(builder, frameGraph);
  }
}

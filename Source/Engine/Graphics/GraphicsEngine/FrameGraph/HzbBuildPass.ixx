module;
#include <nvrhi/nvrhi.h>
#include <algorithm>
#include <cmath>
export module Engine.Graphics.HzbBuildPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;

namespace gfx
{
  namespace
  {
    constexpr uint32 c_maxHzbLevels = 16;
    constexpr uint32 c_groupSize    = 8;

    struct HzbLevelDims
    {
      uint32 width  = 1;
      uint32 height = 1;
      uint32 levels = 1;
    };

    HzbLevelDims currentLevelDims(const RenderFrameContext& context)
    {
      const auto fbInfo = context.pFrameBuffer->getFramebufferInfo();
      const uint32 width  = std::max(1u, static_cast<uint32>(fbInfo.width));
      const uint32 height = std::max(1u, static_cast<uint32>(fbInfo.height));
      const uint32 levels = static_cast<uint32>(std::log2(std::max(width, height))) + 1;
      return {width, height, levels};
    }
  }

  export void registerHzbBuildPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::HzbBuild;

    // Level 0: copy the reversed scene depth into HzbCurr.
    {
      CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "HzbSeed"};
      passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
              .addResource(textureSrvDesc(ETextureInstance::SceneDepth))
              .addResource(structuredBufferUavDesc(EBufferInstance::HzbCurr));

      PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
      {
        const auto dims = currentLevelDims(context);
        cmdList->setComputeState(createComputeState(pass));
        cmdList->dispatch((dims.width + c_groupSize - 1) / c_groupSize, (dims.height + c_groupSize - 1) / c_groupSize, 1);
      };

      frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
    }

    // Higher levels: min-reduce level L-1 into level L, ping-ponging between HzbCurr and HzbPrev.
    // Each level is its own pass so nvrhi inserts the required UAV->SRV transitions between them.
    for (uint32 level = 1; level < c_maxHzbLevels; ++level)
    {
      const bool srcIsCurr = (level % 2) == 1; // level-1 lives in Curr for odd dest levels
      const auto src = srcIsCurr ? EBufferInstance::HzbCurr : EBufferInstance::HzbPrev;
      const auto dst = srcIsCurr ? EBufferInstance::HzbPrev : EBufferInstance::HzbCurr;

      CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "HzbReduce"};
      passDesc.addResource(pushConstantsDesc(sizeof(uint32)))
              .addResource(constantBufferDesc(EBufferInstance::FrameData))
              .addResource(structuredBufferSrvDesc(src))
              .addResource(structuredBufferUavDesc(dst));

      PassExecuteFunction execFunc = [level](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
      {
        const auto dims = currentLevelDims(context);
        if (level >= dims.levels)
          return;

        const uint32 dimX = std::max(1u, dims.width >> level);
        const uint32 dimY = std::max(1u, dims.height >> level);

        cmdList->setComputeState(createComputeState(pass));
        cmdList->setPushConstants(&level, sizeof(uint32));
        cmdList->dispatch((dimX + c_groupSize - 1) / c_groupSize, (dimY + c_groupSize - 1) / c_groupSize, 1);
      };

      frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
    }

    // Consolidate: copy the odd levels that ended up in HzbPrev back into HzbCurr so the
    // final pyramid is contiguous for the culling queries.
    {
      CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "HzbConsolidate"};
      passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
              .addResource(structuredBufferSrvDesc(EBufferInstance::HzbPrev))
              .addResource(structuredBufferUavDesc(EBufferInstance::HzbCurr));

      PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
      {
        const auto dims = currentLevelDims(context);
        uint64 total    = 0;
        for (uint32 level = 1; level < dims.levels; level += 2)
        {
          const uint32 dimX = std::max(1u, dims.width >> level);
          const uint32 dimY = std::max(1u, dims.height >> level);
          total += static_cast<uint64>(dimX) * dimY;
        }
        if (total == 0)
          return;

        cmdList->setComputeState(createComputeState(pass));
        cmdList->dispatch((static_cast<uint32>(total) + 63) / 64, 1, 1);
      };

      frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
    }
  }
}
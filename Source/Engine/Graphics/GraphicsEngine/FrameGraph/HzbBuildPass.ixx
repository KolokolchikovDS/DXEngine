module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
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

    // The update build runs after the late draw; it has no consumers when the HZB occlusion is
    // disabled. In the culling preview the CullingDepth pass re-renders the full visible set
    // from the culling camera first, so the update build seeds from the frozen camera's depth.
    bool updateBuildNeeded(const RenderFrameContext& context)
    {
      return (context.cullingFlags & CULL_FLAG_GPU_OCCLUSION_HZB) != 0;
    }

    // The early build seeds from the early draw's depth. In the culling preview the early draw
    // is skipped and the late pass reads the previous frame's update build instead; running the
    // early build here would overwrite that pyramid with stale depth.
    bool earlyBuildNeeded(const RenderFrameContext& context)
    {
      return (context.cullingFlags & CULL_FLAG_CULLING_PREVIEW) == 0;
    }

    void registerHzbBuildPassInternal(const CRenderPassBuilder& builder, CFrameGraph& frameGraph, bool seedIntoPrev)
    {
      const auto renderPassInstance = seedIntoPrev ? ERenderPassInstance::HzbBuildUpdate : ERenderPassInstance::HzbBuild;
      const auto seedTarget         = seedIntoPrev ? EBufferInstance::HzbPrev : EBufferInstance::HzbCurr;

      // Level 0: copy the reversed scene depth into the target pyramid buffer.
      {
        CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "HzbSeed"};
        passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
                .addResource(textureSrvDesc(ETextureInstance::SceneDepth))
                .addResource(structuredBufferUavDesc(seedTarget));

        PassExecuteFunction execFunc = [seedIntoPrev](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
        {
          if (seedIntoPrev ? !updateBuildNeeded(context) : !earlyBuildNeeded(context))
            return;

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
        const bool srcIsCurr = (level % 2) == (seedIntoPrev ? 0u : 1u); // level-1 lives in Curr for odd dest levels
        const auto src = srcIsCurr ? EBufferInstance::HzbCurr : EBufferInstance::HzbPrev;
        const auto dst = srcIsCurr ? EBufferInstance::HzbPrev : EBufferInstance::HzbCurr;

        CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "HzbReduce"};
        passDesc.addResource(pushConstantsDesc(sizeof(uint32)))
                .addResource(constantBufferDesc(EBufferInstance::FrameData))
                .addResource(structuredBufferSrvDesc(src))
                .addResource(structuredBufferUavDesc(dst));

        PassExecuteFunction execFunc = [level, seedIntoPrev](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
        {
          if (seedIntoPrev ? !updateBuildNeeded(context) : !earlyBuildNeeded(context))
            return;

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

      // Consolidate: copy the odd levels that ended up in the opposite buffer back into the
      // target so the final pyramid is contiguous for the culling queries.
      {
        const auto oddSrc = seedIntoPrev ? EBufferInstance::HzbCurr : EBufferInstance::HzbPrev;

        CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "HzbConsolidate"};
        passDesc.addResource(constantBufferDesc(EBufferInstance::FrameData))
                .addResource(structuredBufferSrvDesc(oddSrc))
                .addResource(structuredBufferUavDesc(seedTarget));

        PassExecuteFunction execFunc = [seedIntoPrev](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
        {
          if (seedIntoPrev ? !updateBuildNeeded(context) : !earlyBuildNeeded(context))
            return;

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

  // Builds the HZB pyramid from the early render's depth into HzbCurr.
  export void registerHzbBuildPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    registerHzbBuildPassInternal(builder, frameGraph, false);
  }

  // Builds the HZB pyramid from the final frame depth (early + late) into HzbPrev so the
  // update phase can re-test the early-pass meshlets against the complete occlusion.
  export void registerHzbBuildUpdatePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    registerHzbBuildPassInternal(builder, frameGraph, true);
  }
}

module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.XegtaoPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  namespace
  {
    // XeGTAO and the legacy SSAO share the SsaoHistory target (via XegtaoResolve),
    // so the lit draws and the debug views consume either backend unchanged.
    // The chain runs on the final depth + normals, same slot as SsaoPass.
    bool xegtaoPassActive(const RenderFrameContext& context) noexcept
    {
      if (!context.ssaoEnabled || !context.xegtaoEnabled)
        return false;
      return context.renderMode == RENDER_MODE_LIT || context.renderMode == RENDER_MODE_NIGHT ||
          context.renderMode == RENDER_MODE_SSAO || context.renderMode == RENDER_MODE_NORMALS_RT;
    }

    void dispatch2D(nvrhi::CommandListHandle cmdList, uint32 width, uint32 height, uint32 groupX, uint32 groupY)
    {
      cmdList->dispatch((width + groupX - 1) / groupX, (height + groupY - 1) / groupY, 1);
    }
  } // namespace

  export void registerXegtaoPrefilterPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::XegtaoPrefilter;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "XegtaoPrefilter"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::XegtaoConstants))
            .addResource(textureSrvDesc(ETextureInstance::SceneDepth))
            .addResource(samplerDesc(ESamplerInstance::PointClamp))
            .addResource(textureUavMipDesc(ETextureInstance::XegtaoDepth, 0))
            .addResource(textureUavMipDesc(ETextureInstance::XegtaoDepth, 1))
            .addResource(textureUavMipDesc(ETextureInstance::XegtaoDepth, 2))
            .addResource(textureUavMipDesc(ETextureInstance::XegtaoDepth, 3))
            .addResource(textureUavMipDesc(ETextureInstance::XegtaoDepth, 4));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (!xegtaoPassActive(context))
        return;
      cmdList->setComputeState(createComputeState(pass));

      const auto fbInfo = context.pFrameBuffer->getFramebufferInfo();
      // One thread per 2x2 block (16x16 pixels per 8x8 group).
      cmdList->dispatch(
          (static_cast<uint32>(fbInfo.width) + 15) / 16, (static_cast<uint32>(fbInfo.height) + 15) / 16, 1);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }

  export void registerXegtaoMainPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::XegtaoMain;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "XegtaoMain"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::XegtaoConstants))
            .addResource(textureSrvDesc(ETextureInstance::XegtaoDepth))
            .addResource(textureSrvDesc(ETextureInstance::SceneNormals))
            .addResource(samplerDesc(ESamplerInstance::PointClamp))
            .addResource(textureUavDesc(ETextureInstance::XegtaoAO))
            .addResource(textureUavDesc(ETextureInstance::XegtaoEdges));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (!xegtaoPassActive(context))
        return;
      cmdList->setComputeState(createComputeState(pass));

      const auto fbInfo = context.pFrameBuffer->getFramebufferInfo();
      dispatch2D(cmdList, static_cast<uint32>(fbInfo.width), static_cast<uint32>(fbInfo.height), 8, 8);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }

  export void registerXegtaoDenoisePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::XegtaoDenoise;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "XegtaoDenoise"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::XegtaoConstants))
            .addResource(textureSrvDesc(ETextureInstance::XegtaoAO))
            .addResource(textureSrvDesc(ETextureInstance::XegtaoEdges))
            .addResource(samplerDesc(ESamplerInstance::PointClamp))
            .addResource(textureUavDesc(ETextureInstance::XegtaoAOPong));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (!xegtaoPassActive(context))
        return;
      cmdList->setComputeState(createComputeState(pass));

      // Two horizontal pixels per thread.
      const auto fbInfo = context.pFrameBuffer->getFramebufferInfo();
      dispatch2D(cmdList, (static_cast<uint32>(fbInfo.width) + 1) / 2, static_cast<uint32>(fbInfo.height), 8, 8);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }

  export void registerXegtaoDenoise2Pass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::XegtaoDenoise2;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "XegtaoDenoise2"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::XegtaoConstants))
            .addResource(textureSrvDesc(ETextureInstance::XegtaoAOPong))
            .addResource(textureSrvDesc(ETextureInstance::XegtaoEdges))
            .addResource(samplerDesc(ESamplerInstance::PointClamp))
            .addResource(textureUavDesc(ETextureInstance::XegtaoAO));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (!xegtaoPassActive(context))
        return;
      cmdList->setComputeState(createComputeState(pass));

      // Two horizontal pixels per thread.
      const auto fbInfo = context.pFrameBuffer->getFramebufferInfo();
      dispatch2D(cmdList, (static_cast<uint32>(fbInfo.width) + 1) / 2, static_cast<uint32>(fbInfo.height), 8, 8);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }

  export void registerXegtaoDenoiseLastPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::XegtaoDenoiseLast;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "XegtaoDenoiseLast"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::XegtaoConstants))
            .addResource(textureSrvDesc(ETextureInstance::XegtaoAO))
            .addResource(textureSrvDesc(ETextureInstance::XegtaoEdges))
            .addResource(samplerDesc(ESamplerInstance::PointClamp))
            .addResource(textureUavDesc(ETextureInstance::XegtaoAOPong));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (!xegtaoPassActive(context))
        return;
      cmdList->setComputeState(createComputeState(pass));

      const auto fbInfo = context.pFrameBuffer->getFramebufferInfo();
      dispatch2D(cmdList, (static_cast<uint32>(fbInfo.width) + 1) / 2, static_cast<uint32>(fbInfo.height), 8, 8);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }

  export void registerXegtaoResolvePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::XegtaoResolve;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "XegtaoResolve"};
    passDesc.addResource(textureSrvDesc(ETextureInstance::XegtaoAOPong))
            .addResource(textureUavDesc(ETextureInstance::SsaoHistory));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (!xegtaoPassActive(context))
        return;
      cmdList->setComputeState(createComputeState(pass));

      const auto fbInfo = context.pFrameBuffer->getFramebufferInfo();
      dispatch2D(cmdList, static_cast<uint32>(fbInfo.width), static_cast<uint32>(fbInfo.height), 8, 8);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}

module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.CacaoPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  namespace
  {
    // FidelityFX-CACAO chain (third AO backend). Like XeGTAO it resolves into
    // the shared SsaoHistory, so lit draws and debug views need no changes.
    // Downsampled chain at QUALITY_HIGH with input normals:
    // prepare depths+mips, prepare normals, 4 x generate, 4 x blur (count 2
    // selects the Blur2 entry), bilateral smart upscale to full res.
    // NOTE: the CACAO_* intermediates debug views need fresh data too, so the
    // chain also runs in those modes (otherwise they show stale/clear).
    bool cacaoPassActive(const RenderFrameContext& context) noexcept
    {
      if (!context.ssaoEnabled || !context.cacaoEnabled)
        return false;
      return context.renderMode == RENDER_MODE_LIT || context.renderMode == RENDER_MODE_NIGHT ||
          context.renderMode == RENDER_MODE_SSAO || context.renderMode == RENDER_MODE_NORMALS_RT ||
          context.renderMode == RENDER_MODE_CACAO_DEPTH || context.renderMode == RENDER_MODE_CACAO_NORMALS ||
          context.renderMode == RENDER_MODE_CACAO_AO;
    }

    void dispatch2D(nvrhi::CommandListHandle cmdList, uint32 width, uint32 height, uint32 groupX, uint32 groupY)
    {
      cmdList->dispatch((width + groupX - 1) / groupX, (height + groupY - 1) / groupY, 1);
    }

    void quarterSize(uint32 renderWidth, uint32 renderHeight, uint32& quarterWidth, uint32& quarterHeight) noexcept
    {
      const uint32 halfWidth    = (renderWidth + 1) / 2;
      const uint32 halfHeight   = (renderHeight + 1) / 2;
      quarterWidth              = (halfWidth + 1) / 2;
      quarterHeight             = (halfHeight + 1) / 2;
    }

    void addCacaoSamplers(CRenderPassDesc& passDesc)
    {
      // Fixed s0-s4 order matching ffx_cacao_bindings.hlsl; s3 duplicates
      // point-clamp (the tap sampler is point + clamp), s4 is point + border.
      passDesc.addResource(samplerDesc(ESamplerInstance::PointClamp))
              .addResource(samplerDesc(ESamplerInstance::PointMirror))
              .addResource(samplerDesc(ESamplerInstance::LinearClamp))
              .addResource(samplerDesc(ESamplerInstance::PointClamp))
              .addResource(samplerDesc(ESamplerInstance::PointBorder));
    }
  } // namespace

  export void registerCacaoPrepareDepthsPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::CacaoPrepareDepths;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "CacaoPrepareDepths"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::CacaoConstants))
            .addResource(textureSrvDesc(ETextureInstance::SceneDepth));
    addCacaoSamplers(passDesc);
    passDesc.addResource(textureUavMipDesc(ETextureInstance::CacaoDepth, 0))
            .addResource(textureUavMipDesc(ETextureInstance::CacaoDepth, 1))
            .addResource(textureUavMipDesc(ETextureInstance::CacaoDepth, 2))
            .addResource(textureUavMipDesc(ETextureInstance::CacaoDepth, 3));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (!cacaoPassActive(context))
        return;
      cmdList->setComputeState(createComputeState(pass));

      const auto fbInfo = context.pFrameBuffer->getFramebufferInfo();
      uint32 quarterWidth  = 0;
      uint32 quarterHeight = 0;
      quarterSize(static_cast<uint32>(fbInfo.width), static_cast<uint32>(fbInfo.height), quarterWidth, quarterHeight);
      dispatch2D(cmdList, quarterWidth, quarterHeight, 8, 8);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }

  export void registerCacaoPrepareNormalsPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::CacaoPrepareNormals;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "CacaoPrepareNormals"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::CacaoConstants))
            .addResource(textureSrvDesc(ETextureInstance::SceneNormals));
    addCacaoSamplers(passDesc);
    passDesc.addResource(textureUavDesc(ETextureInstance::CacaoNormals));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (!cacaoPassActive(context))
        return;
      cmdList->setComputeState(createComputeState(pass));

      const auto fbInfo = context.pFrameBuffer->getFramebufferInfo();
      uint32 quarterWidth  = 0;
      uint32 quarterHeight = 0;
      quarterSize(static_cast<uint32>(fbInfo.width), static_cast<uint32>(fbInfo.height), quarterWidth, quarterHeight);
      dispatch2D(cmdList, quarterWidth, quarterHeight, 8, 8);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }

  namespace
  {
    void registerCacaoGeneratePass(
        const CRenderPassBuilder& builder, CFrameGraph& frameGraph, ERenderPassInstance renderPassInstance,
        EBufferInstance constants, uint32 slice)
    {
      CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "CacaoGenerate"};
      passDesc.addResource(constantBufferDesc(constants))
              .addResource(textureSrvSliceDesc(ETextureInstance::CacaoDepth, slice))
              .addResource(textureSrvDesc(ETextureInstance::CacaoNormals))
              .addResource(textureSrvDesc(ETextureInstance::CacaoLoadCounter))
              .addResource(textureSrvDesc(ETextureInstance::CacaoImportance))
              .addResource(textureSrvDesc(ETextureInstance::CacaoAOPong));
      addCacaoSamplers(passDesc);
      passDesc.addResource(textureUavSliceDesc(ETextureInstance::CacaoAOPing, slice));

      PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
      {
        if (!cacaoPassActive(context))
          return;
        cmdList->setComputeState(createComputeState(pass));

        const auto fbInfo = context.pFrameBuffer->getFramebufferInfo();
        uint32 quarterWidth  = 0;
        uint32 quarterHeight = 0;
        quarterSize(static_cast<uint32>(fbInfo.width), static_cast<uint32>(fbInfo.height), quarterWidth, quarterHeight);
        dispatch2D(cmdList, quarterWidth, quarterHeight, 8, 8);
      };

      frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
    }

    void registerCacaoBlurPass(
        const CRenderPassBuilder& builder, CFrameGraph& frameGraph, ERenderPassInstance renderPassInstance,
        EBufferInstance constants, uint32 slice)
    {
      CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "CacaoBlur"};
      passDesc.addResource(constantBufferDesc(constants))
              .addResource(textureSrvSliceDesc(ETextureInstance::CacaoAOPing, slice));
      addCacaoSamplers(passDesc);
      passDesc.addResource(textureUavSliceDesc(ETextureInstance::CacaoAOPong, slice));

      PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
      {
        if (!cacaoPassActive(context))
          return;
        cmdList->setComputeState(createComputeState(pass));

        // One 16x16 group covers a 60x44 block (see Draw: 4 * 16 - 2 * count).
        const auto fbInfo = context.pFrameBuffer->getFramebufferInfo();
        uint32 quarterWidth  = 0;
        uint32 quarterHeight = 0;
        quarterSize(static_cast<uint32>(fbInfo.width), static_cast<uint32>(fbInfo.height), quarterWidth, quarterHeight);
        dispatch2D(cmdList, quarterWidth, quarterHeight, 60, 44);
      };

      frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
    }
  } // namespace

  export void registerCacaoGeneratePasses(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    registerCacaoGeneratePass(builder, frameGraph, ERenderPassInstance::CacaoGenerate0, EBufferInstance::CacaoConstantsPass0, 0);
    registerCacaoGeneratePass(builder, frameGraph, ERenderPassInstance::CacaoGenerate1, EBufferInstance::CacaoConstantsPass1, 1);
    registerCacaoGeneratePass(builder, frameGraph, ERenderPassInstance::CacaoGenerate2, EBufferInstance::CacaoConstantsPass2, 2);
    registerCacaoGeneratePass(builder, frameGraph, ERenderPassInstance::CacaoGenerate3, EBufferInstance::CacaoConstantsPass3, 3);
  }

  export void registerCacaoBlurPasses(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    registerCacaoBlurPass(builder, frameGraph, ERenderPassInstance::CacaoBlur0, EBufferInstance::CacaoConstantsPass0, 0);
    registerCacaoBlurPass(builder, frameGraph, ERenderPassInstance::CacaoBlur1, EBufferInstance::CacaoConstantsPass1, 1);
    registerCacaoBlurPass(builder, frameGraph, ERenderPassInstance::CacaoBlur2, EBufferInstance::CacaoConstantsPass2, 2);
    registerCacaoBlurPass(builder, frameGraph, ERenderPassInstance::CacaoBlur3, EBufferInstance::CacaoConstantsPass3, 3);
  }

  export void registerCacaoUpscalePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::CacaoUpscale;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Compute, "CacaoUpscale"};
    passDesc.addResource(constantBufferDesc(EBufferInstance::CacaoConstants))
            .addResource(textureSrvDesc(ETextureInstance::CacaoAOPong))
            .addResource(textureSrvDesc(ETextureInstance::SceneDepth))
            .addResource(textureSrvDesc(ETextureInstance::CacaoDepth));
    addCacaoSamplers(passDesc);
    passDesc.addResource(textureUavDesc(ETextureInstance::SsaoHistory));

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (!cacaoPassActive(context))
        return;
      cmdList->setComputeState(createComputeState(pass));

      const auto fbInfo = context.pFrameBuffer->getFramebufferInfo();
      dispatch2D(cmdList, static_cast<uint32>(fbInfo.width), static_cast<uint32>(fbInfo.height), 16, 16);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}

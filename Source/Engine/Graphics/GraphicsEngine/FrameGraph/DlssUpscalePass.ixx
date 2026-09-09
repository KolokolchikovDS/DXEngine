module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.DlssUpscalePassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.DLSS;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;


namespace gfx
{
  export void registerDlssUpscalePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph, CDlssManager& dlssManager)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::DlssUpscale;

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::None, "DlssUpscale"};

    PassExecuteFunction execFunc = [&dlssManager](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (!dlssManager.isActive())
        return;
      if (context.renderMode != RENDER_MODE_LIT && context.renderMode != RENDER_MODE_NIGHT)
        return;

      const auto colorIn = pass.resourceManager().textureHandle(ETextureInstance::SceneColor);
      const auto depth   = pass.resourceManager().textureHandle(ETextureInstance::SceneDepth);
      const auto mvec    = pass.resourceManager().textureHandle(ETextureInstance::SceneMotionVectors);
      const auto colorOut = pass.resourceManager().textureHandle(ETextureInstance::UpscaledColor);

      auto pNativeCommandList = cmdList->getNativeObject(nvrhi::ObjectTypes::D3D12_GraphicsCommandList);
      auto pColorIn  = colorIn->getNativeObject(nvrhi::ObjectTypes::D3D12_Resource);
      auto pDepth    = depth->getNativeObject(nvrhi::ObjectTypes::D3D12_Resource);
      auto pMvec     = mvec->getNativeObject(nvrhi::ObjectTypes::D3D12_Resource);
      auto pColorOut = colorOut->getNativeObject(nvrhi::ObjectTypes::D3D12_Resource);

      const auto renderWidth  = dlssManager.renderWidth();
      const auto renderHeight = dlssManager.renderHeight();
      const auto outputInfo   = context.pPresentFrameBuffer->getFramebufferInfo();

      dlssManager.evaluate(
          pNativeCommandList,
          pColorIn,
          pDepth,
          pMvec,
          pColorOut,
          renderWidth,
          renderHeight,
          static_cast<uint32>(outputInfo.width),
          static_cast<uint32>(outputInfo.height),
          context.jitterOffset,
          context.renderView,
          context.renderProj,
          context.prevRenderViewProj);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}
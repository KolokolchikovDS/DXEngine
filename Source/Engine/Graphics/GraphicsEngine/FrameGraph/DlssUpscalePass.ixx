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
      // The reflectance guides are the denoise step's own input: they carry the surface the deferred
      // shading pass resolved, so they are only tagged while that pass is the one that shaded the
      // frame (see the renderer, which arms the switch together with the guides).
      const auto diffuseAlbedo   = pass.resourceManager().textureHandle(ETextureInstance::GuideDiffuseAlbedo);
      const auto specularAlbedo  = pass.resourceManager().textureHandle(ETextureInstance::GuideSpecularAlbedo);
      const auto normalRoughness = pass.resourceManager().textureHandle(ETextureInstance::GuideNormalRoughness);

      DlssUpscaleInputs inputs;
      inputs.pCommandList    = cmdList->getNativeObject(nvrhi::ObjectTypes::D3D12_GraphicsCommandList);
      inputs.pColorIn        = colorIn->getNativeObject(nvrhi::ObjectTypes::D3D12_Resource);
      inputs.pDepth          = depth->getNativeObject(nvrhi::ObjectTypes::D3D12_Resource);
      inputs.pMotionVectors  = mvec->getNativeObject(nvrhi::ObjectTypes::D3D12_Resource);
      inputs.pDiffuseAlbedo  = diffuseAlbedo->getNativeObject(nvrhi::ObjectTypes::D3D12_Resource);
      inputs.pSpecularAlbedo = specularAlbedo->getNativeObject(nvrhi::ObjectTypes::D3D12_Resource);
      inputs.pNormalRoughness = normalRoughness->getNativeObject(nvrhi::ObjectTypes::D3D12_Resource);
      inputs.pColorOut       = colorOut->getNativeObject(nvrhi::ObjectTypes::D3D12_Resource);
      inputs.renderWidth     = dlssManager.renderWidth();
      inputs.renderHeight    = dlssManager.renderHeight();

      const auto outputInfo  = context.pPresentFrameBuffer->getFramebufferInfo();
      inputs.outputWidth     = static_cast<uint32>(outputInfo.width);
      inputs.outputHeight    = static_cast<uint32>(outputInfo.height);
      inputs.jitterOffset    = context.jitterOffset;
      inputs.view            = context.renderView;
      inputs.proj            = context.renderProj;
      inputs.prevViewProj    = context.prevRenderViewProj;

      dlssManager.evaluate(inputs);
    };

    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc)));
  }
}
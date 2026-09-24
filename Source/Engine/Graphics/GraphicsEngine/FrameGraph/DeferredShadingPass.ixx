module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Core/CheckMacros.h>
export module Engine.Graphics.DeferredShadingPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;
import Engine.Graphics.Ddgi;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  // The lighting step of the deferred path: one fullscreen triangle over the surface targets the
  // geometry pass stored, shaded with the material evaluation the forward pixel shader shares. It runs
  // between the last opaque geometry and the copy the transmissive materials read, so everything that
  // blends over the frame sees a lit scene.
  export void registerDeferredShadingPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph, const CDdgiManager& ddgi)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::DeferredShading;

    // The pass binds its own framebuffer - the lit scene color and the normal guide, plus the
    // reflectance and normal guides of the denoise step - so the pipeline has to be built for those
    // targets: a mismatch with the bound attachments makes the backend drop the draw, and the
    // geometry would keep whatever the frame held before.
    nvrhi::FramebufferInfo shadingFramebufferInfo{};
    shadingFramebufferInfo.addColorFormat(nvrhi::Format::RGBA16_FLOAT);
    shadingFramebufferInfo.addColorFormat(nvrhi::Format::RGBA8_UNORM);
    shadingFramebufferInfo.addColorFormat(nvrhi::Format::RGBA8_UNORM);
    shadingFramebufferInfo.addColorFormat(nvrhi::Format::RGBA8_UNORM);
    shadingFramebufferInfo.addColorFormat(nvrhi::Format::RGBA16_FLOAT);

    CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Graphics, "DeferredShading"};
    passDesc.setUseBindlessTextures(true)
            .setFramebufferInfoOverride(shadingFramebufferInfo)
            .addResource(constantBufferDesc(EBufferInstance::FrameData))
            .addResource(textureSrvDesc(ETextureInstance::GBuffer0))
            .addResource(textureSrvDesc(ETextureInstance::GBuffer1))
            .addResource(textureSrvDesc(ETextureInstance::GBuffer2))
            .addResource(textureSrvDesc(ETextureInstance::SceneDepth))
            .addResource(structuredBufferSrvDesc(EBufferInstance::Materials))
            .addResource(textureSrvDesc(ETextureInstance::SunShadowMap))
            .addResource(textureSrvDesc(ETextureInstance::LocalShadowAtlas))
            .addResource(textureSrvDesc(ETextureInstance::SsaoHistory))
            .addResource(textureSrvDesc(ETextureInstance::EnvironmentRadiance))
            .addResource(textureSrvDesc(ETextureInstance::EnvironmentIrradiance))
            .addResource(textureSrvDesc(ETextureInstance::SceneColorCopy))
            .addResource(structuredBufferSrvDesc(EBufferInstance::HzbPrev))
            .addResource(textureSrvDesc(ETextureInstance::CloudShadowMap))
            .addResource(textureSrvDesc(ETextureInstance::RtShadow))
            .addResource(textureSrvDesc(ETextureInstance::RtDiLighting))
            // The probe volume of the traced indirect light: the packed description the volume passes
            // publish, the two atlases the sampling reads and the probe data the SDK's sampling takes
            // with them (the volume has no relocation and no classification, so it is never sampled -
            // it is bound because the volume's resource struct asks for it). The order here is the
            // register assignment the shader declares: t15..t18. The atlases sample through the linear
            // clamp sampler already bound at s1 - the SDK's bilinear one.
            .addResource(structuredBufferSrvDesc(EBufferInstance::DdgiVolumes))
            .addResource(textureSrvDesc(ETextureInstance::DdgiIrradiance))
            .addResource(textureSrvDesc(ETextureInstance::DdgiDistance))
            .addResource(textureSrvDesc(ETextureInstance::DdgiProbeData))
            .addResource(textureSrvDesc(ETextureInstance::RtReflection))
            .addResource(textureSrvDesc(ETextureInstance::RtAODenoised))
            .addResource(samplerDesc(ESamplerInstance::AnisotropicWrap))
            .addResource(samplerDesc(ESamplerInstance::LinearClamp))
            .addResource(samplerDesc(ESamplerInstance::PointWrap))
            .addResource(samplerDesc(ESamplerInstance::PointClamp))
            .addResource(samplerDesc(ESamplerInstance::Shadow));

    PassExecuteFunction execFunc = [&ddgi](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      if (!context.deferredShading)
        return;

      // The deferred path owns the lit modes; the debug views present themselves and keep the scene
      // color from whatever the geometry pass wrote. The normal view is the exception: the frame's
      // normal guide is this pass's own output, so the view has to run the pass to show it.
      if (context.renderMode != RENDER_MODE_LIT && context.renderMode != RENDER_MODE_NIGHT && context.renderMode != RENDER_MODE_NORMALS_RT)
        return;

      // The volume description the sampling reads carries the frame's placement and intensity. The
      // probe trace publishes the same value, but only on the frames the traced indirect light is on;
      // this pass is the consumer that knows the frame it shades, so it writes it either way - with a
      // zero intensity on the frames the volume is off, which is what silences the term.
      const auto volume = ddgi.volume();
      pass.resourceManager().updateBuffer(cmdList, EBufferInstance::DdgiVolumes, context.counts.frameIndex, &volume, 1);

      // The guides describe a surface, which is what the pass finds with the depth: the pixels it
      // leaves to the sky keep values from however many frames ago the last surface covered them, and
      // the denoiser reads them reprojected. Clearing them here makes the background deterministic
      // (zero reflectance, a normal along the view axis), which is what the denoiser expects of a
      // pixel that has no surface.
      cmdList->clearTextureFloat(pass.resourceManager().textureHandle(ETextureInstance::GuideDiffuseAlbedo),
                                 nvrhi::TextureSubresourceSet{}, nvrhi::Color(0.0f));
      cmdList->clearTextureFloat(pass.resourceManager().textureHandle(ETextureInstance::GuideSpecularAlbedo),
                                 nvrhi::TextureSubresourceSet{}, nvrhi::Color(0.0f));
      cmdList->clearTextureFloat(pass.resourceManager().textureHandle(ETextureInstance::GuideNormalRoughness),
                                 nvrhi::TextureSubresourceSet{}, nvrhi::Color(0.0f, 0.0f, 1.0f, 0.0f));

      auto state = createGraphicsState(pass, context.pShadingFrameBuffer);
      // The shared surface evaluation samples the material textures through the bindless table, so the
      // draw has to bind it: without the set every texture sample reads a null descriptor and comes
      // back as zero - the material evaluation then shades dielectric defaults or plain black.
      state.addBindingSet(pass.resourceManager().bindlessTextureTable());
      cmdList->setGraphicsState(state);

      nvrhi::DrawArguments drawArguments;
      drawArguments.vertexCount = 3;
      cmdList->draw(drawArguments);
    };

    nvrhi::RenderState baseState;
    baseState.depthStencilState.depthTestEnable  = false;
    baseState.depthStencilState.depthWriteEnable = false;
    // The fullscreen triangle flips winding against the default back face culling - the other
    // fullscreen passes set the same thing.
    baseState.rasterState.cullMode = nvrhi::RasterCullMode::None;
    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc), baseState));
  }
}

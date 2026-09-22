module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.LocalShadowPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;


namespace gfx
{
  namespace
  {
    // Push constants mirror MeshletDepth.hlsl: draw list + view kind + caster slot.
    struct SpotShadowPushConstants
    {
      uint32 drawListIndex = 0;
      uint32 viewKind      = VIEW_KIND_LOCAL_CASTER;
      uint32 viewIndex     = 0;
    };

    // Push constants mirror ShadowParaboloid.hlsl.
    struct PointShadowPushConstants
    {
      uint32 drawListIndex = 0;
      uint32 casterIndex   = 0;
      uint32 faceIndex     = 0; // 0 = front (+Z), 1 = back (-Z)
    };

    nvrhi::FramebufferInfo localShadowFramebufferInfo()
    {
      // Must match the local shadow atlas framebuffer: dummy colors plus D32 depth.
      auto info = nvrhi::FramebufferInfo{};
      info.addColorFormat(nvrhi::Format::R8_UNORM);
      info.addColorFormat(nvrhi::Format::R8_UNORM);
      info.setDepthFormat(nvrhi::Format::D32);
      return info;
    }

    CRenderPassDesc makeShadowDepthPassDesc(
        ERenderPassInstance passInstance,
        FString shaderName,
        uint32 pushConstantsSize)
    {
      CRenderPassDesc passDesc{passInstance, ERenderPassType::Meshlet, std::move(shaderName)};
      passDesc.setUseBindlessTextures(true)
              .setFramebufferInfoOverride(localShadowFramebufferInfo())
              .addResource(pushConstantsDesc(pushConstantsSize))
              .addResource(constantBufferDesc(EBufferInstance::FrameData))
              .addResource(rawBufferSrvDesc(EBufferInstance::MeshletVertexPositions))
              .addResource(structuredBufferSrvDesc(EBufferInstance::MeshletTriangles))
              .addResource(structuredBufferSrvDesc(EBufferInstance::VisibleMeshlets))
              .addResource(structuredBufferSrvDesc(EBufferInstance::VisibleInstanceMatrices))
              .addResource(rawBufferSrvDesc(EBufferInstance::FrameCounts))
              .addResource(rawBufferSrvDesc(EBufferInstance::MeshletVertexAttributes))
              .addResource(structuredBufferSrvDesc(EBufferInstance::Materials))
              .addResource(samplerDesc(ESamplerInstance::AnisotropicWrap))
              .addResource(samplerDesc(ESamplerInstance::LinearClamp))
              .addResource(samplerDesc(ESamplerInstance::PointWrap))
              .addResource(samplerDesc(ESamplerInstance::PointClamp));
      return passDesc;
    }

    nvrhi::RenderState shadowDepthRenderState()
    {
      // Backface rejection stays off (double-sided materials); the depth pixel
      // shaders export color, so writes stay masked.
      nvrhi::RenderState renderState{};
      renderState.rasterState.cullMode                 = nvrhi::RasterCullMode::None;
      renderState.depthStencilState.depthTestEnable    = true;
      renderState.depthStencilState.depthWriteEnable   = true;
      renderState.depthStencilState.depthFunc          = nvrhi::ComparisonFunc::Less;
      renderState.blendState.targets[0].colorWriteMask = static_cast<nvrhi::ColorMask>(0);
      return renderState;
    }

    // Viewport + scissor for one atlas tile from the caster rect (uv space).
    void setTileViewport(nvrhi::MeshletState& state, const Vec4& atlasRect)
    {
      const float atlasSize = static_cast<float>(LOCAL_SHADOW_ATLAS_SIZE);
      const float minX      = atlasRect.x() * atlasSize;
      const float minY      = atlasRect.y() * atlasSize;
      const float sizeX     = atlasRect.z() * atlasSize;
      const float sizeY     = atlasRect.w() * atlasSize;

      const nvrhi::Viewport viewport{minX, minX + sizeX, minY, minY + sizeY, 0.0f, 1.0f};
      state.viewport.viewports[0]    = viewport;
      state.viewport.scissorRects[0] = nvrhi::Rect{viewport};
    }
  }

  export void registerSpotShadowPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::SpotShadow;

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      // Local lights shade only in night mode (see calcDirectLighting).
      if (context.renderMode != RENDER_MODE_NIGHT)
        return;

      // The atlas stays fresh in every path, including the ray traced one: the opaque shading takes
      // its shadows from tracing, but the forward transparents (lamp globes) shade with their own
      // surface against this atlas, and a frozen one would hang the previous camera's shadows on them.

      auto* shadowFramebuffer = pass.resourceManager().localShadowFramebuffer();
      nvrhi::utils::ClearDepthStencilAttachment(cmdList, shadowFramebuffer, 1.0f, 0);

      for (uint32 slot = 0; const auto& caster : pass.resourceManager().localShadowCasters())
      {
        if (static_cast<uint32>(caster.params.x()) != LOCAL_SHADOW_FACE_SPOT)
        {
          ++slot;
          continue;
        }

        auto state = createMeshletState(pass, shadowFramebuffer, pass.meshletPipeline());
        state.indirectParams = pass.resourceManager().bufferHandle(EBufferInstance::MeshletDrawArgs);
        state.addBindingSet(pass.resourceManager().bindlessTextureTable());
        setTileViewport(state, caster.atlasRect[0]);
        cmdList->setMeshletState(state);

        const SpotShadowPushConstants push{0, VIEW_KIND_LOCAL_CASTER, slot};
        cmdList->setPushConstants(&push, sizeof(push));
        cmdList->dispatchMeshIndirect(0, 1);
        ++slot;
      }
    };

    auto passDesc = makeShadowDepthPassDesc(renderPassInstance, "MeshletDepth", sizeof(SpotShadowPushConstants));
    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc), shadowDepthRenderState()));
  }

  export void registerPointShadowPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    constexpr auto renderPassInstance = ERenderPassInstance::PointShadow;

    PassExecuteFunction execFunc = [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
    {
      // Local lights shade only in night mode (see calcDirectLighting).
      if (context.renderMode != RENDER_MODE_NIGHT)
        return;

      // The atlas stays fresh in every path, including the ray traced one: the opaque shading takes
      // its shadows from tracing, but the forward transparents (lamp globes) shade with their own
      // surface against this atlas, and a frozen one would hang the previous camera's shadows on them.

      auto* shadowFramebuffer = pass.resourceManager().localShadowFramebuffer();
      nvrhi::utils::ClearDepthStencilAttachment(cmdList, shadowFramebuffer, 1.0f, 0);

      for (uint32 slot = 0; const auto& caster : pass.resourceManager().localShadowCasters())
      {
        if (static_cast<uint32>(caster.params.x()) != LOCAL_SHADOW_FACE_POINT)
        {
          ++slot;
          continue;
        }

        for (uint32 face = 0; face < 2; ++face)
        {
          auto state = createMeshletState(pass, shadowFramebuffer, pass.meshletPipeline());
          state.indirectParams = pass.resourceManager().bufferHandle(EBufferInstance::MeshletDrawArgs);
          state.addBindingSet(pass.resourceManager().bindlessTextureTable());
          setTileViewport(state, caster.atlasRect[face]);
          cmdList->setMeshletState(state);

          const PointShadowPushConstants push{0, slot, face};
          cmdList->setPushConstants(&push, sizeof(push));
          cmdList->dispatchMeshIndirect(0, 1);
        }
        ++slot;
      }
    };

    auto passDesc = makeShadowDepthPassDesc(renderPassInstance, "ShadowParaboloid", sizeof(PointShadowPushConstants));
    frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc), shadowDepthRenderState()));
  }
}

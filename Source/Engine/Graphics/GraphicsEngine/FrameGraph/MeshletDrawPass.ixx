module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
#include <Shared/SharedRenderTypes.h>
#include "Shared/EngineSettings.h"
export module Engine.Graphics.MeshletDrawPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;


namespace gfx
{
  namespace
  {
    // Which part of the frame a draw pass owns: the early opaque phase clears the frame and draws the
    // early set, the late one adds what the fresh HZB revealed, and the transparent list is drawn last
    // - after the scene color copy that the transmissive materials read (KHR_materials_transmission).
    enum class EMeshletDrawPhase
    {
      EarlyOpaque,
      LateOpaque,
      Transparent,
    };

    void buildMeshletDrawPass(
        ERenderPassInstance renderPassInstance,
        const CRenderPassBuilder& builder,
        CFrameGraph& frameGraph,
        EMeshletDrawPhase phase,
        bool gBufferVariant)
    {
      CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Meshlet, "MeshletDraw"};
      passDesc.setUseBindlessTextures(true)
              .setWireframeVariant(true)
              .setDoubleSidedVariant(true)
              .setGBufferVariant(gBufferVariant)
              .setRendersToScene(true)
              .addResource(pushConstantsDesc(sizeof(uint32) * 2))
              .addResource(constantBufferDesc(EBufferInstance::FrameData))
              .addResource(rawBufferSrvDesc(EBufferInstance::MeshletVertexPositions))
              .addResource(rawBufferSrvDesc(EBufferInstance::MeshletVertexAttributes))
              .addResource(structuredBufferSrvDesc(EBufferInstance::MeshletTriangles))
              .addResource(structuredBufferSrvDesc(EBufferInstance::VisibleMeshlets))
              .addResource(structuredBufferSrvDesc(EBufferInstance::VisibleInstanceMatrices))
              .addResource(rawBufferSrvDesc(EBufferInstance::FrameCounts))
              .addResource(structuredBufferSrvDesc(EBufferInstance::Materials))
              .addResource(structuredBufferSrvDesc(EBufferInstance::TransparentVisibleMeshlets))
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
              .addResource(samplerDesc(ESamplerInstance::AnisotropicWrap))
              .addResource(samplerDesc(ESamplerInstance::LinearClamp))
              .addResource(samplerDesc(ESamplerInstance::PointWrap))
              .addResource(samplerDesc(ESamplerInstance::PointClamp))
              .addResource(samplerDesc(ESamplerInstance::Shadow));

      nvrhi::RenderState transparentState;
      setAlphaBlendState(transparentState);
      transparentState.rasterState.cullMode                  = nvrhi::RasterCullMode::None;
      transparentState.depthStencilState.depthTestEnable     = true;
      transparentState.depthStencilState.depthWriteEnable    = false;
      passDesc.setExtraMeshletPipeline("MeshletDraw", transparentState);

      PassExecuteFunction execFunc = [phase](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
      {
        const bool preview = (context.cullingFlags & CULL_FLAG_CULLING_PREVIEW) != 0;

        // The G-buffer debug views tell the pass to store surface inputs instead of shading, and so does
        // the deferred path in its lit modes: the transparent list keeps shading (it blends over the
        // lit frame) and so do the debug views of the forward path. The RtDi lighting view (X) needs
        // the surfaces stored as well, or it would shade the resampling inputs of two frames ago.
        const bool gBufferDebugView = context.renderMode >= RENDER_MODE_GBUFFER_NORMAL && context.renderMode <= RENDER_MODE_GBUFFER_MATERIAL;
        const bool litMode          = context.renderMode == RENDER_MODE_LIT || context.renderMode == RENDER_MODE_NIGHT ||
                                      context.renderMode == RENDER_MODE_RTDI;
        // The frame's view space normal guide is produced by whichever pass shades the surfaces: on the
        // deferred path that is the deferred shading pass, so the normal view has to store the surfaces
        // as well. Letting the geometry draw straight into the guide would present the forward pixel
        // shader's normals - the other path's answer to the same question - and it is the guide the
        // upscaler and the ambient occlusion read, so the view has to show what they get.
        const bool normalGuideView  = context.renderMode == RENDER_MODE_NORMALS_RT && context.deferredShading;
        const bool gBufferView =
            (gBufferDebugView || normalGuideView || (context.deferredShading && litMode)) && phase != EMeshletDrawPhase::Transparent;
        auto* pFrameBuffer = gBufferView ? context.pGBufferFrameBuffer : context.pFrameBuffer;

        // The scene background clears to opaque white with a zero alpha. The tonemap pass keeps
        // the zero-alpha background as display white and tonemaps everything that was drawn,
        // so the empty sky stays pure white like the old LDR clear. At night the flat is dark
        // instead (opaque, so the tonemap takes the curve, not the white shortcut) - a white night
        // sky would outshine the lamps. Matches what SkyBackground writes in the deferred path.
        const bool nightBackground = context.renderMode == RENDER_MODE_NIGHT;
        const nvrhi::Color clearColor{nightBackground ? NIGHT_SKY_LUMINANCE : 1.0f, nightBackground ? NIGHT_SKY_LUMINANCE : 1.0f,
                                      nightBackground ? NIGHT_SKY_LUMINANCE : 1.0f, nightBackground ? 1.0f : 0.0f};

        if (phase == EMeshletDrawPhase::EarlyOpaque)
        {
          // Early pass: in the culling preview it is skipped; the dedicated camera-1 depth pass
          // (CullingDepth) renders the early set from the culling camera to seed the HZB.
          if (preview)
            return;
          if (gBufferView)
          {
            // The G-buffer holds no clear value on purpose: a pixel is a surface only where this pass
            // wrote one, and the shading pass tells that apart by the depth.
            nvrhi::utils::ClearColorAttachment(cmdList, pFrameBuffer, 3, nvrhi::Color(0.0f));
            // The scene's view space normal guide is not one of those targets, so nothing else clears
            // it on this path: the deferred shading pass fills it later and only where it finds a
            // surface, and every pixel it skips - the sky and anything else that has no surface
            // behind it - keeps the normals of an older frame. Those are view space, so a moved camera
            // makes them meaningless, and the upscaler reads the guide of every pixel. The forward
            // branch below clears the same target: this is the same value, the sky's own normal.
            nvrhi::utils::ClearColorAttachment(cmdList, context.pFrameBuffer, 2, nvrhi::Color(0.5f, 0.5f, 1.0f, 0.0f));
          }
          else
          {
            nvrhi::utils::ClearColorAttachment(cmdList, pFrameBuffer, 0, clearColor);
            nvrhi::utils::ClearColorAttachment(cmdList, pFrameBuffer, 1, nvrhi::Color(0.0f));
            nvrhi::utils::ClearColorAttachment(cmdList, pFrameBuffer, 2, nvrhi::Color(0.5f, 0.5f, 1.0f, 0.0f));
          }
          nvrhi::utils::ClearDepthStencilAttachment(cmdList, pFrameBuffer, 1.0f, 0);
        }
        else if (phase == EMeshletDrawPhase::LateOpaque && preview)
        {
          // Late pass in the preview mode re-clears the frame because the early pass did not run.
          nvrhi::utils::ClearColorAttachment(cmdList, pFrameBuffer, 0, clearColor);
          nvrhi::utils::ClearColorAttachment(cmdList, pFrameBuffer, 1, nvrhi::Color(0.0f));
          nvrhi::utils::ClearColorAttachment(cmdList, pFrameBuffer, 2, nvrhi::Color(0.5f, 0.5f, 1.0f, 0.0f));
          nvrhi::utils::ClearDepthStencilAttachment(cmdList, pFrameBuffer, 1.0f, 0);
        }

        const auto buildState = [&pass, &context, pFrameBuffer](nvrhi::MeshletPipelineHandle pipeline)
        {
          auto state = createMeshletState(pass, pFrameBuffer, pipeline);
          state.indirectParams = pass.resourceManager().bufferHandle(EBufferInstance::MeshletDrawArgs);
          state.addBindingSet(pass.resourceManager().bindlessTextureTable());
          return state;
        };

        const auto isWireframe = context.renderMode == RENDER_MODE_WIREFRAME;
        const auto opaquePipeline = preview       ? (isWireframe ? pass.wireframeMeshletPipeline() : pass.doubleSidedMeshletPipeline())
                                    : isWireframe ? pass.wireframeMeshletPipeline()
                                    : gBufferView ? pass.gBufferMeshletPipeline()
                                                  : pass.meshletPipeline();
        const auto transparentPipeline = preview
                                             ? (isWireframe ? pass.wireframeMeshletPipeline() : pass.doubleSidedExtraMeshletPipeline())
                                             : (isWireframe ? pass.wireframeMeshletPipeline() : pass.extraMeshletPipeline());

        constexpr uint32 opaqueDrawListIndex      = 0;
        constexpr uint32 transparentDrawListIndex = 1;

        const auto drawMeshlets = [&](nvrhi::MeshletPipelineHandle pipeline, uint32 drawListIndex, uint32 materialClass)
        {
          cmdList->setMeshletState(buildState(pipeline));
          const uint32 pushConstants[2] = {drawListIndex, materialClass};
          cmdList->setPushConstants(pushConstants, sizeof(pushConstants));
          cmdList->dispatchMeshIndirect(drawListIndex * sizeof(DispatchIndirectArgs), 1);
        };

        if (phase == EMeshletDrawPhase::Transparent)
        {
          // The transparent list is drawn once, after every opaque phase: alpha blending is
          // order-dependent, an early-blended transparent would be overwritten by the late opaque
          // pass, and the transmissive materials among them read the scene color copy.
          drawMeshlets(transparentPipeline, transparentDrawListIndex, MATERIAL_CLASS_ALL);
          return;
        }

        if (preview || isWireframe)
        {
          // Both debug views draw everything: the preview shows both faces of every material,
          // the wireframe draws every edge, so both skip the per-class split below.
          drawMeshlets(opaquePipeline, opaqueDrawListIndex, MATERIAL_CLASS_ALL);
        }
        else
        {
          // The rasterizer culls backfaces of single-sided geometry, so two-sided materials are
          // drawn from a separate dispatch through the cull-free pipeline (see MeshletDraw.hlsl).
          drawMeshlets(gBufferView ? pass.gBufferMeshletPipeline() : pass.meshletPipeline(), opaqueDrawListIndex, MATERIAL_CLASS_SINGLE_SIDED);
          drawMeshlets(gBufferView ? pass.gBufferDoubleSidedMeshletPipeline() : pass.doubleSidedMeshletPipeline(), opaqueDrawListIndex, MATERIAL_CLASS_DOUBLE_SIDED);
        }
      };

      // Single-sided meshlets are culled by hardware backface culling; the per-material
      // doubleSided flag is honored by routing those materials through the cull-free variant,
      // and degenerate/near-plane primitives stay with the software cull in the mesh shader.
      nvrhi::RenderState baseState;
      baseState.rasterState.cullMode = nvrhi::RasterCullMode::Back;

      frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc), baseState));
    }
  }

  export void registerMeshletDrawPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    buildMeshletDrawPass(ERenderPassInstance::MeshletDraw, builder, frameGraph, EMeshletDrawPhase::EarlyOpaque, true);
  }

  export void registerMeshletDrawLatePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    buildMeshletDrawPass(ERenderPassInstance::MeshletDrawLate, builder, frameGraph, EMeshletDrawPhase::LateOpaque, true);
  }

  export void registerMeshletDrawTransparentPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    // The transparent list blends over the lit frame, so it always shades and never stores surfaces.
    buildMeshletDrawPass(ERenderPassInstance::MeshletDrawTransparent, builder, frameGraph, EMeshletDrawPhase::Transparent, false);
  }
}
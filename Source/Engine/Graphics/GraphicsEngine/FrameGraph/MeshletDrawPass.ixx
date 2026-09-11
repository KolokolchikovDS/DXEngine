module;
#include <nvrhi/nvrhi.h>
#include <nvrhi/utils.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.MeshletDrawPassRegistry;

import Engine.Graphics.RenderPassCommon;
import Engine.Graphics.RenderPassUtils;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  namespace
  {
    void buildMeshletDrawPass(
        ERenderPassInstance renderPassInstance,
        const CRenderPassBuilder& builder,
        CFrameGraph& frameGraph,
        bool clearAttachments)
    {
      CRenderPassDesc passDesc{renderPassInstance, ERenderPassType::Meshlet, "MeshletDraw"};
      passDesc.setUseBindlessTextures(true)
              .setWireframeVariant(true)
              .setDoubleSidedVariant(true)
              .setRendersToScene(true)
              .addResource(pushConstantsDesc(sizeof(uint32)))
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

      PassExecuteFunction execFunc = [clearAttachments](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameContext& context)
      {
        const bool preview = (context.cullingFlags & CULL_FLAG_CULLING_PREVIEW) != 0;

        // The scene background clears to opaque white with a zero alpha. The tonemap pass keeps
        // the zero-alpha background as display white and tonemaps everything that was drawn,
        // so the empty sky stays pure white like the old LDR clear.
        const nvrhi::Color clearColor{1.0f, 1.0f, 1.0f, 0.0f};

        if (clearAttachments)
        {
          // Early pass: in the culling preview it is skipped; the dedicated camera-1 depth pass
          // (CullingDepth) renders the early set from the culling camera to seed the HZB.
          if (preview)
            return;
          nvrhi::utils::ClearColorAttachment(cmdList, context.pFrameBuffer, 0, clearColor);
          nvrhi::utils::ClearColorAttachment(cmdList, context.pFrameBuffer, 1, nvrhi::Color(0.0f));
          nvrhi::utils::ClearColorAttachment(cmdList, context.pFrameBuffer, 2, nvrhi::Color(0.5f, 0.5f, 1.0f, 0.0f));
          nvrhi::utils::ClearDepthStencilAttachment(cmdList, context.pFrameBuffer, 1.0f, 0);
        }
        else if (preview)
        {
          // Late pass in the preview mode re-clears the frame because the early pass did not run.
          nvrhi::utils::ClearColorAttachment(cmdList, context.pFrameBuffer, 0, clearColor);
          nvrhi::utils::ClearColorAttachment(cmdList, context.pFrameBuffer, 1, nvrhi::Color(0.0f));
          nvrhi::utils::ClearColorAttachment(cmdList, context.pFrameBuffer, 2, nvrhi::Color(0.5f, 0.5f, 1.0f, 0.0f));
          nvrhi::utils::ClearDepthStencilAttachment(cmdList, context.pFrameBuffer, 1.0f, 0);
        }

        const auto buildState = [&pass, &context](nvrhi::MeshletPipelineHandle pipeline)
        {
          auto state = createMeshletState(pass, context.pFrameBuffer, pipeline);
          state.indirectParams = pass.resourceManager().bufferHandle(EBufferInstance::MeshletDrawArgs);
          state.addBindingSet(pass.resourceManager().bindlessTextureTable());
          return state;
        };

        const auto isWireframe = context.renderMode == RENDER_MODE_WIREFRAME;
        const auto opaquePipeline = preview
                                        ? (isWireframe ? pass.wireframeMeshletPipeline() : pass.doubleSidedMeshletPipeline())
                                        : (isWireframe ? pass.wireframeMeshletPipeline() : pass.meshletPipeline());
        const auto transparentPipeline = preview
                                             ? (isWireframe ? pass.wireframeMeshletPipeline() : pass.doubleSidedExtraMeshletPipeline())
                                             : (isWireframe ? pass.wireframeMeshletPipeline() : pass.extraMeshletPipeline());

        constexpr uint32 opaqueDrawListIndex      = 0;
        constexpr uint32 transparentDrawListIndex = 1;

        cmdList->setMeshletState(buildState(opaquePipeline));
        cmdList->setPushConstants(&opaqueDrawListIndex, sizeof(uint32));
        cmdList->dispatchMeshIndirect(0, 1);

        // The early pass draws opaque only. Transparents accumulate across both phases
        // (see ResetCounters) and are drawn once by the late pass after all opaque:
        // alpha blending is order-dependent, and an early-blended transparent would be
        // overwritten by the late opaque pass wherever the depth test passes.
        // The late pass (clearAttachments == false) always draws both lists.
        if (clearAttachments)
          return;

        cmdList->setMeshletState(buildState(transparentPipeline));
        cmdList->setPushConstants(&transparentDrawListIndex, sizeof(uint32));
        cmdList->dispatchMeshIndirect(sizeof(DispatchIndirectArgs), 1);
      };

      // Backface rejection is done in software per triangle (cullPrimitive) so the
      // per-material doubleSided flag can be honored; the rasterizer cull stays off.
      nvrhi::RenderState baseState;
      baseState.rasterState.cullMode = nvrhi::RasterCullMode::None;

      frameGraph.addPass(renderPassInstance, builder.buildRenderPass(std::move(passDesc), std::move(execFunc), baseState));
    }
  }

  export void registerMeshletDrawPass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    buildMeshletDrawPass(ERenderPassInstance::MeshletDraw, builder, frameGraph, true);
  }

  export void registerMeshletDrawLatePass(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    buildMeshletDrawPass(ERenderPassInstance::MeshletDrawLate, builder, frameGraph, false);
  }
}
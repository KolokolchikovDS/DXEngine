export module Engine.Graphics.RenderPassRegistry;

import Engine.Graphics.FrameGraph;
import Engine.Graphics.RenderPassBuilder;
import Engine.Graphics.DLSS;

import Engine.Graphics.InstanceCullPassRegistry;
import Engine.Graphics.MeshletCullArgsPassRegistry;
import Engine.Graphics.MeshletCullPassRegistry;
import Engine.Graphics.MeshletDrawArgsPassRegistry;
import Engine.Graphics.MeshletDrawPassRegistry;
import Engine.Graphics.SsaoPassRegistry;
import Engine.Graphics.XegtaoPassRegistry;
import Engine.Graphics.CacaoPassRegistry;
import Engine.Graphics.ShadowWavePassRegistry;
import Engine.Graphics.SunShadowPassRegistry;
import Engine.Graphics.LocalShadowPassRegistry;
import Engine.Graphics.HzbBuildPassRegistry;
import Engine.Graphics.ResetCountersPassRegistry;
import Engine.Graphics.CullingDepthPassRegistry;
import Engine.Graphics.FrustumDebugPassRegistry;
import Engine.Graphics.InstanceCullLatePassRegistry;
import Engine.Graphics.MeshletCullLatePassRegistry;
import Engine.Graphics.MeshletCullUpdatePassRegistry;
import Engine.Graphics.DebugDrawPassRegistry;
import Engine.Graphics.TonemapPassRegistry;
import Engine.Graphics.DlssUpscalePassRegistry;
import Engine.Graphics.ScreenSpaceTextPassRegistry;
import Engine.Graphics.CompositePassRegistry;

namespace gfx
{
  export void registerRenderPasses(const CRenderPassBuilder& builder, CFrameGraph& frameGraph, CDlssManager& dlssManager)
  {
    // Shadow wave first: brute-force shadow-LOD set over CPU-kept instances while
    // the culling buffers are scratch. The shadow depth passes below consume it;
    // the early wave clears and overwrites everything afterwards.
    registerInstanceCullShadowPass(builder, frameGraph);
    registerMeshletCullArgsShadowPass(builder, frameGraph);
    registerMeshletCullShadowPass(builder, frameGraph);
    registerMeshletDrawArgsShadowPass(builder, frameGraph);

    // Sun CSM tiles, then the local atlas tiles (night mode only); all sample
    // the shadow set built above.
    registerSunShadowPass(builder, frameGraph);
    registerSpotShadowPass(builder, frameGraph);
    registerPointShadowPass(builder, frameGraph);

    // Early pass: cull instances/meshlets visible last frame and render them to rebuild the HZB.
    registerInstanceCullPass(builder, frameGraph);
    registerMeshletCullArgsPass(builder, frameGraph);
    registerMeshletCullPass(builder, frameGraph);
    registerMeshletDrawArgsPass(builder, frameGraph);
    registerMeshletDrawPass(builder, frameGraph);

    // Build the hierarchical depth buffer from the early render's depth.
    registerHzbBuildPass(builder, frameGraph);

    // Reset the live counters between passes; persistent frame-wide stats stay intact.
    registerResetCountersPass(builder, frameGraph);

    // Late pass: occlusion cull against the fresh HZB and draw newly visible opaque meshlets.
    // Transparents from both phases are drawn once here, after all opaque (see ResetCounters).
    registerInstanceCullLatePass(builder, frameGraph);
    registerMeshletCullArgsLatePass(builder, frameGraph);
    registerMeshletCullLatePass(builder, frameGraph);
    registerMeshletDrawArgsLatePass(builder, frameGraph);
    registerMeshletDrawLatePass(builder, frameGraph);

    // SSAO from the final depth + normals; the draws above sampled last frame's.
    // XeGTAO is an alternative backend for the same slot (A/B toggle).
    registerSsaoPass(builder, frameGraph);
    registerXegtaoPrefilterPass(builder, frameGraph);
    registerXegtaoMainPass(builder, frameGraph);
    registerXegtaoDenoisePass(builder, frameGraph);
    registerXegtaoDenoiseLastPass(builder, frameGraph);
    registerXegtaoResolvePass(builder, frameGraph);

    // FidelityFX-CACAO chain (third backend, same SsaoHistory slot).
    registerCacaoPrepareDepthsPass(builder, frameGraph);
    registerCacaoPrepareNormalsPass(builder, frameGraph);
    registerCacaoGeneratePasses(builder, frameGraph);
    registerCacaoBlurPasses(builder, frameGraph);
    registerCacaoUpscalePass(builder, frameGraph);

    // Culling preview only: render the full visible set from the culling camera into the depth
    // buffer so the HZB update build matches the frozen camera instead of the render camera.
    registerCullingDepthPass(builder, frameGraph);

    // Rebuild the HZB from the final frame depth (early + late) and re-test the early-pass
    // meshlets against it so the ones occluded by the late pass drop out of the next frame's
    // early pass.
    registerHzbBuildUpdatePass(builder, frameGraph);
    registerMeshletCullUpdatePass(builder, frameGraph);

    // Culling preview only: translucent planes of the frozen camera's frustum.
    registerFrustumDebugPass(builder, frameGraph);

    registerDebugDrawPass(builder, frameGraph);
    registerDlssUpscalePass(builder, frameGraph, dlssManager);
    registerTonemapPass(builder, frameGraph);
    registerScreenSpaceTextPass(builder, frameGraph);
    registerCompositePass(builder, frameGraph);
  }
}
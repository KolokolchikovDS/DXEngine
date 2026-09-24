export module Engine.Graphics.RenderPassRegistry;

import Engine.Graphics.FrameGraph;
import Engine.Graphics.RenderPassBuilder;
import Engine.Graphics.DLSS;

import Engine.Graphics.EnvironmentBakePassRegistry;
import Engine.Graphics.AtmospherePassRegistry;
import Engine.Graphics.CloudsPassRegistry;
import Engine.Graphics.SkyBackgroundPassRegistry;
import Engine.Graphics.InstanceCullPassRegistry;
import Engine.Graphics.MeshletCullArgsPassRegistry;
import Engine.Graphics.MeshletCullPassRegistry;
import Engine.Graphics.MeshletDrawArgsPassRegistry;
import Engine.Graphics.MeshletDrawPassRegistry;
import Engine.Graphics.SceneColorCopyPassRegistry;
import Engine.Graphics.XegtaoPassRegistry;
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
import Engine.Graphics.BloomPassRegistry;
import Engine.Graphics.TonemapPassRegistry;
import Engine.Graphics.DlssUpscalePassRegistry;
import Engine.Graphics.ScreenSpaceTextPassRegistry;
import Engine.Graphics.CompositePassRegistry;
import Engine.Graphics.RtSmokePassRegistry;
import Engine.Graphics.RtShadowPassRegistry;
import Engine.Graphics.RtDiPassRegistry;
import Engine.Graphics.GBufferDebugPassRegistry;
import Engine.Graphics.DeferredShadingPassRegistry;
import Engine.Graphics.RtScene;
import Engine.Graphics.Rtxdi;
import Engine.Graphics.Ddgi;
import Engine.Graphics.DdgiProbeTracePassRegistry;
import Engine.Graphics.DdgiUpdatePassRegistry;
import Engine.Graphics.RtReflectionPassRegistry;
import Engine.Graphics.RtAOPassRegistry;
import Engine.Graphics.DdgiBlendPassRegistry;

namespace gfx
{
  export void registerRenderPasses(const CRenderPassBuilder& builder, CFrameGraph& frameGraph, CDlssManager& dlssManager, const CRtScene& rtScene, CRtxdiManager& rtxdi, CDdgiManager& ddgi)
  {
    // Atmosphere lookup tables first: the sky background, the environment bake and anything
    // else that reads the sky sample them.
    registerAtmospherePasses(builder, frameGraph);

    // The cloud field is procedural noise and weather, generated the same way and just as
    // unconditionally: the passes early out once the textures hold their content. The shadow the
    // layer casts on the ground follows right after, since it walks those very fields.
    registerCloudNoisePasses(builder, frameGraph);
    registerCloudShadowPass(builder, frameGraph);

    // Environment first: the scene draws below sample the baked cubemaps.
    registerEnvironmentBakePass(builder, frameGraph);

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

    // The cloud march reads the depth of the early opaque pass and the sky background composites
    // its result, so it lands between the two; the pass right after it stores what it resolved as
    // the history of the next frame.
    registerCloudsPass(builder, frameGraph);
    registerCloudsHistoryCopyPass(builder, frameGraph);

    // Background: fills what the early opaque pass left empty, before the late pass adds
    // its geometry and the transparents blend over it.
    registerSkyBackgroundPass(builder, frameGraph);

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

    // The traced sun shadows land before the shading that consumes them, and only where there is a
    // structure to trace: the pass itself also checks the frame's flag.
    if (rtScene.valid())
      registerRtShadowPass(builder, frameGraph, rtScene);

    // The resampled direct light reads the same structure and lands right next to it: it samples the
    // lights for every pixel of the G-buffer and leaves the result for the shading below.
    if (rtxdi.valid())
      registerRtDiPass(builder, frameGraph, rtxdi);

    // The probe volume of the ray traced indirect light: the trace reads the same structure and the
    // two blending dispatches turn its rays into the atlases the shading of this frame samples.
    // Everything lands before that shading, and both passes check the frame's own flag as well.
    if (rtScene.valid())
    {
      // The traced reflections land next to the shadows and the direct light: the shading of this frame
      // reads all three, and the pass needs the structure the geometry of this frame has just filled.
      registerRtReflectionPass(builder, frameGraph, rtScene, rtxdi);
      // The occlusion lands with them: the shading of this frame reads the G-buffer, the shadow, the
      // direct light and both traced terms as one surface.
      registerRtAOPass(builder, frameGraph, rtScene, rtxdi);
      registerRtAODenoisePass(builder, frameGraph, rtxdi);

      registerDdgiProbeTracePass(builder, frameGraph, rtScene, ddgi);
      // The rays the trace just wrote take on the second bounce before anything consumes them.
      registerDdgiBouncePass(builder, frameGraph, ddgi);
      // Relocation and classification read the rays the trace just wrote and settle where the probes
      // are and which of them count; the blending that follows consumes both.
      registerDdgiUpdatePasses(builder, frameGraph, ddgi);
      registerDdgiBlendPasses(builder, frameGraph, ddgi);
    }

    // The lighting step of the deferred path lands between the last opaque geometry and the copy the
    // transmissive materials read. It samples the probe volume's atlases, so it takes the manager the
    // volume's passes publish their description through.
    registerDeferredShadingPass(builder, frameGraph, ddgi);

    // The transmissive materials read what is behind them from the frame as it is after all opaque
    // geometry, so the copy lands between the opaque phases and the transparent list.
    registerSceneColorCopyPass(builder, frameGraph);
    registerSceneColorCopyDownsamplePasses(builder, frameGraph);
    registerMeshletDrawTransparentPass(builder, frameGraph);

    // Aerial perspective over the finished scene (opaque and transparent), before the upscaler
    // and the tonemap turn it into pixels.
    registerAtmosphereFogPass(builder, frameGraph);

    // SSAO from the final depth + normals; the draws above sampled last frame's.
    registerXegtaoPrefilterPass(builder, frameGraph);
    registerXegtaoMainPass(builder, frameGraph);
    registerXegtaoDenoisePass(builder, frameGraph);
    registerXegtaoDenoise2Pass(builder, frameGraph);
    registerXegtaoDenoiseLastPass(builder, frameGraph);
    registerXegtaoResolvePass(builder, frameGraph);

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

    // Bloom over the finished HDR scene: the emissive and other above-one pixels glow, and the
    // tonemap adds the pyramid before the exposure curve.
    registerBloomPasses(builder, frameGraph);

    // Ray tracing debug view of the foundation: traces the scene's acceleration structures into its
    // own target, which the tonemap presents on request.
    if (rtScene.valid())
      registerRtSmokePass(builder, frameGraph, rtScene);

    // G-buffer debug presentation: reads the surface targets the geometry pass writes, so it is
    // registered next to the pass that fills them.
    registerGBufferDebugPass(builder, frameGraph);

    registerDlssUpscalePass(builder, frameGraph, dlssManager);
    registerTonemapPass(builder, frameGraph);
    registerScreenSpaceTextPass(builder, frameGraph);
    registerCompositePass(builder, frameGraph);
  }
}
module;
#include <Windows.h>
#include <nvrhi/nvrhi.h>
#include <Shared/SharedConstants.h>
export module Engine.Graphics.Renderer;

import Engine.Graphics.FrameGraph;

import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.RHI.DX12.MemoryInfo;
import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.ShaderFactory;
import Engine.Graphics.DLSS;
import Engine.Graphics.RtScene;
import Engine.Graphics.Rtxdi;
import Engine.Graphics.Ddgi;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;
import Engine.Foundation.IdsExport;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;

namespace gfx
{
  export class CRenderer
  {
  public:
    CRenderer(HWND, int32 width, int32 height, bool startFullscreen);
    ~CRenderer();
    void init();

    void draw(const core::RenderPayload&);

    CRenderResourceManager& resourceManager() noexcept { return m_renderResources; }
    const CRenderResourceManager& resourceManager() const noexcept { return m_renderResources; }

    // TEMP-PROBE: frames this renderer has drawn, so the probe drivers on the app side share one clock.
    size_t probeFrameCounter() const noexcept { return m_probeCounter; }

    dx12::GpuMemoryInfo gpuMemoryInfo() const { return m_renderResources.gpuMemoryInfo(); }

    const FVector<float>& passTimesMs() const { return m_frameGraph.passTimesMs(); }
    const FVector<FString>& passNames() const { return m_frameGraph.passNames(); }
    bool passTimesValid() const { return m_frameGraph.passTimesValid(); }
    
    void onWindowSizeChanged(int32 width, int32 height);

    void setUpscalerMode(EDlssMode mode);
    EDlssMode dlssMode() const { return m_dlssManager.mode(); }
    const char* dlssModeName() const { return m_dlssManager.modeName(); }

    // False on a device without inline ray queries: the ray traced path is not available there and
    // the app keeps its debug views and toggles for it out of reach.
    bool rayTracingAvailable() const { return m_rtScene.valid(); }

  private:
    void beginFrame();
    void drawFrame(const core::RenderPayload&);
    void dumpProbeTargets(nvrhi::CommandListHandle cmdList); // TEMP-PROBE

    // Follows the render size the upscaler asks for. The denoise switch can move it - the plugin it
    // selects answers for its own size - so it is applied whenever the renderer touches the switch or
    // the mode, before the frame binds anything to the old one.
    void applyUpscalerRenderSize();

    // Builds the RTXDI sampling context and the resources that follow it when the ray traced path runs
    // for a render size or light set the context does not cover yet. The default covers the lights the
    // engine can publish, which is what the context is created with before a frame has been seen.
    void ensureRtxdi(size_t frameLightCount = RTXDI_MAX_LOCAL_LIGHTS);

    
    CDlssManager m_dlssManager;
    dx12::CD3D12DeviceManager m_deviceManager;
    dx12::CD3D12FrameManager m_frameManager;
    CShaderFactory m_shaderFactory;
    CRtScene m_rtScene;
    CRtxdiManager m_rtxdi;
    // The probe volume of the ray traced indirect light: its grid follows the camera in whole probe
    // steps, and its passes fill the atlases the shading samples.
    CDdgiManager m_ddgi;
    CRenderResourceManager m_renderResources;
    CFrameGraph m_frameGraph;
    
    EventHandler<int32, int32> m_windowsResizedEvent;
    size_t m_frameIndex = 0;
    // Frames this renderer has submitted: the resampling context takes its frame index from here.
    size_t m_frameCounter = 0;
    // The environment cubemaps are the sky, so they are baked on the first frame and again
    // whenever the sun moved far enough for the reflections to fall out of step with it.
    bool m_environmentBakePending = true;
    bool m_environmentBaked       = false;
    Vec3 m_bakedSunDirection{};
    // The atmosphere lookup tables depend on the atmosphere parameters alone, so they are built
    // on the first frame and only rebuilt when those change.
    bool m_atmosphereLutsPending = true;
    // The cloud noise and the weather map are generated, not loaded: one shot on the first frame.
    bool m_cloudNoisePending = true;
    // The accumulated cloud buffer needs a frame to fill, and the render size changing empties it.
    bool m_cloudHistoryValid = false;
    // Tracks the log line that reports the scene's mesh structures being complete after a load.
    bool m_meshBlasComplete = true;
    // TEMP-PROBE: readbacks of the frame's targets at fixed frames.
    FVector<nvrhi::StagingTextureHandle> m_probeStaging;
    FVector<size_t> m_probeCopyFrame;
    size_t m_probeCounter = 0;
  };
}
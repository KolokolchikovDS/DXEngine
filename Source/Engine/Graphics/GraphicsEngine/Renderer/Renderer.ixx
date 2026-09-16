module;
#include <Windows.h>
export module Engine.Graphics.Renderer;

import Engine.Graphics.FrameGraph;

import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.RHI.DX12.MemoryInfo;
import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.ShaderFactory;
import Engine.Graphics.DLSS;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;
import Engine.Foundation.IdsExport;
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

    dx12::GpuMemoryInfo gpuMemoryInfo() const { return m_renderResources.gpuMemoryInfo(); }

    const FVector<float>& passTimesMs() const { return m_frameGraph.passTimesMs(); }
    const FVector<FString>& passNames() const { return m_frameGraph.passNames(); }
    bool passTimesValid() const { return m_frameGraph.passTimesValid(); }
    
    void onWindowSizeChanged(int32 width, int32 height);

    // Equirectangular source of the environment map; invalid keeps the procedural sky.
    void setEnvironmentTexture(core::CGpuTextureId texture)
    {
      m_environmentTexture     = texture;
      m_environmentBakePending = texture != core::CGpuTextureId::invalid();
    }
    core::CGpuTextureId environmentTexture() const noexcept { return m_environmentTexture; }

    void setUpscalerMode(EDlssMode mode);
    EDlssMode dlssMode() const { return m_dlssManager.mode(); }
    const char* dlssModeName() const { return m_dlssManager.modeName(); }

  private:
    void beginFrame();
    void drawFrame(const core::RenderPayload&);

    
    CDlssManager m_dlssManager;
    dx12::CD3D12DeviceManager m_deviceManager;
    dx12::CD3D12FrameManager m_frameManager;
    CShaderFactory m_shaderFactory;
    CRenderResourceManager m_renderResources;
    CFrameGraph m_frameGraph;
    
    EventHandler<int32, int32> m_windowsResizedEvent;
    size_t m_frameIndex = 0;
    core::CGpuTextureId m_environmentTexture = core::CGpuTextureId::invalid();
    bool m_environmentBakePending = false;
    // The atmosphere lookup tables depend on the atmosphere parameters alone, so they are built
    // on the first frame and only rebuilt when those change.
    bool m_atmosphereLutsPending = true;
  };
}
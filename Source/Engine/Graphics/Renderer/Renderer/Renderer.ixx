module;
#include <Windows.h>
export module Engine.Graphics.Renderer;

import Engine.Graphics.FrameGraph;

import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.RenderResourceManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;
import Engine.Foundation.RenderTypes;

namespace gfx
{
  export class CRenderer
  {
  public:
    CRenderer(HWND, int32 width, int32 height, bool startFullscreen);
    void init();

    void draw(const core::SceneRenderInfo&);

    CRenderResourceManager& gpuBuffersManager() noexcept { return m_renderResources; }
    const CRenderResourceManager& gpuBuffersManager() const noexcept { return m_renderResources; }
    
    void onWindowSizeChanged(int32 width, int32 height);

  private:
    void beginFrame();
    void drawFrame(const core::SceneRenderInfo&);

    
    dx12::CD3D12DeviceManager m_deviceManager;
    dx12::CD3D12FrameManager m_frameManager;
    CRenderResourceManager m_renderResources;
    CFrameGraph m_renderGraph;
    
    EventHandler<int32, int32> m_windowsResizedEvent;
    size_t m_frameIndex = 0;
  };
}
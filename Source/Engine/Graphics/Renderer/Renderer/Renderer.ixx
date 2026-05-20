module;
#include <Windows.h>
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.Renderer;

import Engine.Graphics.RenderGraph;
import Engine.Graphics.Core.Types;
import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.RHI.DX12.NativeQueue;
import Engine.Graphics.RHI.DX12.PipelineStats;
import Engine.Graphics.RenderResourceManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;
import Engine.Foundation.RenderTypes;

namespace gfx
{
  export class CRenderer
  {
  public:
    CRenderer(
        HWND windowHandle,
        int32 width,
        int32 height,
        bool startFullscreen)
      : m_frameManager{[&]
                       {
                         dx12::SBackBufferParams backBufferParams;
                         backBufferParams.windowHandle     = windowHandle;
                         backBufferParams.backBufferWidth  = width;
                         backBufferParams.backBufferHeight = height;
                         backBufferParams.startFullscreen  = startFullscreen;
                         return backBufferParams;
                       }(),
                       m_deviceManager.rhiDevice(),
                       m_deviceManager.nativeFactory(),
                       m_deviceManager.nativeDevice(),
                       m_deviceManager.graphicQueue()},
        m_buffersManager{m_deviceManager.rhiDevice()},
        m_renderGraph{m_deviceManager.rhiDevice(), m_frameManager.framebufferInfo(), m_buffersManager},
        m_windowsResizedEvent{createEventHandler(&getEventStorage().OnMainWindowResized, this, &CRenderer::onWindowSizeChanged)}
    {
      m_instancedBatches.reserve(512);
    }

    void draw(const core::SceneRenderInfo&);

    CRenderResourceManager& gpuBuffersManager() noexcept { return m_buffersManager; }
    const CRenderResourceManager& gpuBuffersManager() const noexcept { return m_buffersManager; }
    
    void onWindowSizeChanged(int32 width, int32 height);

  private:
    void beginFrame();
    
    void updateResources(const core::SceneRenderInfo&);
    void drawFrame(const core::SceneRenderInfo&);
    void updateInstancedBatchesPayload(const core::SceneRenderInfo&);


    dx12::CD3D12DeviceManager m_deviceManager;
    dx12::CD3D12FrameManager m_frameManager;
    CRenderResourceManager m_buffersManager;
    CRenderGraph m_renderGraph;
    EventHandler<int32, int32> m_windowsResizedEvent;
    size_t m_frameIndex = 0;

    FVector<InstancedBatchPayload> m_instancedBatches;
  };
}
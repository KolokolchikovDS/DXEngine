module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.Renderer;
import Engine.Graphics.RenderGraph;
import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.CreationParameters;
import Engine.Graphics.RHI.DX12.NativeQueue;


gfx::CRenderer::CRenderer(dx12::CD3D12DeviceManager& device, HWND windowHandle, int32 width, int32 height, bool startFullscreen)
  : m_frameManager{[&]
                   {
                     dx12::SBackBufferParams backBufferParams;
                     backBufferParams.windowHandle     = windowHandle;
                     backBufferParams.backBufferWidth  = width;
                     backBufferParams.backBufferHeight = height;
                     backBufferParams.startFullscreen  = startFullscreen;
                     return backBufferParams;
                   }(),
                   device.rhiDevice(),
                   device.nativeFactory(),
                   device.nativeDevice(),
                   device.graphicQueue()},
    m_renderGraph{device.rhiDevice(), m_frameManager.framebufferInfo()},
    m_windowsResizedEvent{createEventHandler(&getEventStorage().OnMainWindowResized, this, &CRenderer::onWindowSizeChanged)}
{
}

int8 gfx::CRenderer::beginFrame()
{
  return m_frameManager.beginFrame();
}

void gfx::CRenderer::drawFrame(
    SMeshBuffers buffers,
    nvrhi::BufferHandle instanceDataBuffer,
    const FVector<SRenderItem>& items,
    const SFrameConstants& frameConstant)
{
  m_renderGraph.render(m_frameManager.currentFrameBuffer(), buffers, instanceDataBuffer, items, frameConstant);
}

void gfx::CRenderer::endFrame(dx12::CD3D12GraphicsQueue& queue)
{
  m_frameManager.endFrame(queue);
}

void gfx::CRenderer::onWindowSizeChanged(int32 width, int32 height)
{
  m_frameManager.resize(width, height);
  m_renderGraph.resize();
}
module Engine.Graphics.Renderer;
import Engine.Graphics.RenderGraph;
import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.CreationParameters;
import Engine.Graphics.RHI.DX12.NativeQueue;


gfx::CRenderer::CRenderer(dx12::CD3D12DeviceManager& device, HWND windowHandle, int32 width, int32 height, bool startFullscreen)
  : m_windowsResizedEvent{createEventHandler(&getEventStorage().OnMainWindowResized, this, &CRenderer::onWindowSizeChanged)}
{
  dx12::SBackBufferParams backBufferParams;
  backBufferParams.windowHandle     = windowHandle;
  backBufferParams.backBufferWidth  = width;
  backBufferParams.backBufferHeight = height;
  backBufferParams.startFullscreen  = startFullscreen;

  m_frameManager = makeUniquePtr<dx12::CD3D12FrameManager>(
      backBufferParams,
      device.rhiDevice(),
      device.nativeFactory(),
      device.nativeDevice(),
      device.graphicQueue());

  m_renderGraph = makeUniquePtr<CRenderGraph>(device.rhiDevice(), m_frameManager->framebufferInfo());
}

void gfx::CRenderer::drawFrame(dx12::CD3D12GraphicsQueue& queue, SMeshBuffers buffers, const FVector<core::SRenderItem>& items)
{
  m_frameManager->beginFrame();
  m_renderGraph->render(m_frameManager->currentFrameBuffer(), buffers, items);
  m_frameManager->endFrame(queue);
}

void gfx::CRenderer::onWindowSizeChanged(int32 width, int32 height)
{
  m_frameManager->resize(width, height);
  m_renderGraph->resize();
}
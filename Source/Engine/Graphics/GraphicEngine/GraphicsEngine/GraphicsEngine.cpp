module Engine.Graphics.GraphicsEngine.GraphicsEngine;
import Engine.Graphics.RHI.DX12.CreationParameters;
import Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Foundation.EventSystem;
import Engine.Foundation.CoreTypes;
import <memory>;

gfx::CGraphicsEngine::CGraphicsEngine(HWND windowHandle, int32 width, int32 height, bool startFullscreen)
  : m_windowsResizedEvent{createEventHandler(&getEventStorage().OnMainWindowResized, this, &gfx::CGraphicsEngine::onWindowSizeChanged)}
{
  m_deviceManager = makeUniquePtr<dx12::CD3D12DeviceManager>();

  dx12::SBackBufferParams backBufferParams;
  backBufferParams.windowHandle     = windowHandle;
  backBufferParams.backBufferWidth  = width;
  backBufferParams.backBufferHeight = height;
  backBufferParams.startFullscreen  = startFullscreen;
  m_frameManager                    = makeUniquePtr<dx12::CD3D12FrameManager>(
      backBufferParams,
      m_deviceManager->getRhiDevice(),
      m_deviceManager->getNativeFactory(),
      m_deviceManager->getNativeDevice(),
      m_deviceManager->getGraphicQueue());

  m_renderGraph = makeUniquePtr<CRenderGraph>(m_deviceManager->getRhiDevice());
  m_meshManager = makeUniquePtr<CAllocatedMeshManager>(m_deviceManager->getRhiDevice());
}

void gfx::CGraphicsEngine::drawFrame()
{
  m_frameManager->beginFrame();
  m_renderGraph->render(m_frameManager->currentFrameBuffer());
  m_frameManager->endFrame(m_deviceManager->getGraphicQueue());
}

void gfx::CGraphicsEngine::onWindowSizeChanged(int32 width, int32 height)
{
  m_frameManager->resize(width, height);
  m_renderGraph->resize();
}
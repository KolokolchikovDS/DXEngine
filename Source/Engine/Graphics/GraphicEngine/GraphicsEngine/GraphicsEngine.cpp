module Engine.Graphics.GraphicsEngine.GraphicsEngine;
import Engine.Graphics.RHI.DX12.CreationParameters;
import Engine.Graphics.GraphicsEngine.MeshManager;
import Engine.Foundation.EventSystem;
import Engine.Foundation.CoreTypes;
import <memory>;

gfx::CGraphicsEngine::CGraphicsEngine(HWND windowHandle, int32 width, int32 height, bool startFullscreen)
  : m_windowsResizedEvent{createEventHandler(&getEventStorage().OnMainWindowResized, this, &gfx::CGraphicsEngine::onWindowSizeChanged)}
{
  m_deviceManager = std::make_unique<dx12::CD3D12DeviceManager>();

  dx12::SBackBufferParams backBufferParams;
  backBufferParams.windowHandle     = windowHandle;
  backBufferParams.backBufferWidth  = width;
  backBufferParams.backBufferHeight = height;
  backBufferParams.startFullscreen  = startFullscreen;
  m_frameManager                    = std::make_unique<dx12::CD3D12FrameManager>(
      backBufferParams,
      m_deviceManager->getRhiDevice(),
      m_deviceManager->getNativeFactory(),
      m_deviceManager->getNativeDevice(),
      m_deviceManager->getGraphicQueue());

  m_renderGraph = std::make_unique<CRenderGraph>(m_deviceManager->getRhiDevice());

  m_meshManager = std::make_unique<CMeshManager>(m_deviceManager->getRhiDevice());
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
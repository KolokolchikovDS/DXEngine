module Engine.Graphics.GraphicsEngine.Renderer;
import Engine.Graphics.RHI.DX12.CreationParameters;
import Engine.Graphics.GraphicsEngine.MeshManager;
import Engine.Foundation.EventSystem;
import Engine.Foundation.CoreTypes;
import <memory>;

gfx::CRenderer::CRenderer(HWND windowHandle, int32 width, int32 height, bool startFullscreen)
  : m_windowsResizedEvent{createEventHandler(&getEventStorage().OnMainWindowResized, this, &gfx::CRenderer::onWindowSizeChanged)}
{
  m_pDeviceManager = std::make_unique<dx12::CD3D12DeviceManager>();

  dx12::SBackBufferParams backBufferParams;
  backBufferParams.windowHandle     = windowHandle;
  backBufferParams.backBufferWidth  = width;
  backBufferParams.backBufferHeight = height;
  backBufferParams.startFullscreen  = startFullscreen;
  m_pFrameManager                    = std::make_unique<dx12::CD3D12FrameManager>(
      backBufferParams,
      m_pDeviceManager->getRhiDevice(),
      m_pDeviceManager->getNativeFactory(),
      m_pDeviceManager->getNativeDevice(),
      m_pDeviceManager->getGraphicQueue());

  m_pRenderGraph = std::make_unique<CRenderGraph>(m_pDeviceManager->getRhiDevice());

  m_pMeshManager = std::make_unique<CMeshManager>(*m_pDeviceManager);
}

void gfx::CRenderer::drawFrame()
{
  m_pFrameManager->beginFrame();
  m_pRenderGraph->render(m_pFrameManager->currentFrameBuffer());
  m_pFrameManager->endFrame(m_pDeviceManager->getGraphicQueue());
}

void gfx::CRenderer::onWindowSizeChanged(int32 width, int32 height)
{
  m_pFrameManager->resize(width, height);
  m_pRenderGraph->resize();
}
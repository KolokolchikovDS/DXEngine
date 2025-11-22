module Engine.Graphics;
import Engine.Graphics.GpuGeometryManager;
import Engine.Foundation.EventSystem;
import Engine.Foundation.CoreTypes;
import <memory>;

gfx::CGraphics::CGraphics(HWND windowHandle, int32 width, int32 height, bool startFullscreen)
{
  m_deviceManager   = makeUniquePtr<dx12::CD3D12DeviceManager>();
  m_renderer        = makeUniquePtr<CRenderer>(*m_deviceManager, windowHandle, width, height, startFullscreen);
  m_resourceManager = makeUniquePtr<CResourceManager>(m_deviceManager->rhiDevice());
}

void gfx::CGraphics::drawFrame()
{
  m_renderer->drawFrame(m_deviceManager->graphicQueue());
}
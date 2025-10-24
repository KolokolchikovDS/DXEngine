module Engine.Graphics.GraphicsEngine;

import Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Foundation.EventSystem;
import Engine.Foundation.CoreTypes;
import <memory>;

gfx::CGraphicsEngine::CGraphicsEngine(HWND windowHandle, int32 width, int32 height, bool startFullscreen)

{
  m_deviceManager = makeUniquePtr<dx12::CD3D12DeviceManager>();
  m_renderer      = makeUniquePtr<CRenderer>(*m_deviceManager, windowHandle, width, height, startFullscreen);
  m_meshManager   = makeUniquePtr<CAllocatedMeshManager>(m_deviceManager->rhiDevice());
}

void gfx::CGraphicsEngine::drawFrame()
{
  m_renderer->drawFrame(m_deviceManager->graphicQueue());
}
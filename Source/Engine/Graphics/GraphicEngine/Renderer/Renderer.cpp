module Engine.Graphics.GraphicsEngine;
import Engine.Foundation.CoreTypes;
import <memory>;

gfx::CRenderer::CRenderer(HWND windowHandle, int32 width, int32 height, bool startFullscreen)
{
  m_pDeviceManager = std::make_unique<dx12::CD3D12DeviceManager>(windowHandle, width, height, startFullscreen);
}

void gfx::CRenderer::drawFrame()
{
  m_pDeviceManager->beginFrame();
  m_pDeviceManager->render();
  m_pDeviceManager->endFrame();
}
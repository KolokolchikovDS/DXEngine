module Engine.Graphics.GraphicsEngine;
import Engine.Foundation.CoreTypes;
import <memory>;

gfx::CRenderer::CRenderer(HWND windowHandle, int32 width, int32 height, bool startFullscreen)
{
  dx12::SDeviceCreationParameters deviceParams;
  deviceParams.windowHandle = windowHandle;
  deviceParams.backBufferWidth = width;
  deviceParams.backBufferHeight = height;
  deviceParams.startFullscreen  = startFullscreen;
  m_pDeviceManager = std::make_unique<dx12::CD3D12DeviceManager>(deviceParams);
}

void gfx::CRenderer::drawFrame()
{
  m_pDeviceManager->beginFrame();
  m_pDeviceManager->render();
  m_pDeviceManager->endFrame();
}

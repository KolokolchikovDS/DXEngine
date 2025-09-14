module Engine.Graphics.GraphicsEngine;
import <memory>;

gfx::CRenderer::CRenderer()
{
  m_pDeviceManager = std::make_unique<dx12::CD3D12DeviceManager>();
}
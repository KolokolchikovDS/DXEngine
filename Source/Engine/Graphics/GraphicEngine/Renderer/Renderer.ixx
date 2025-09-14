export module Engine.Graphics.GraphicsEngine;
import Engine.Graphics.RHI.DX12.DeviceManager;
import <memory>;

namespace gfx
{
  export class CRenderer
  {
  public:
    CRenderer();

  private:
    std::unique_ptr<dx12::CD3D12DeviceManager> m_pDeviceManager;
  };
  
}
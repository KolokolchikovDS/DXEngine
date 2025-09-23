module;
#include <Windows.h>
export module Engine.Graphics.GraphicsEngine.Renderer;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Foundation.CoreTypes;
import <memory>;

namespace gfx
{
  export class CRenderer
  {
  public:
    CRenderer(HWND windowHandle, int32 width, int32 height, bool startFullscreen);

    void drawFrame();

  private:
    std::unique_ptr<dx12::CD3D12DeviceManager> m_deviceManager;
    std::unique_ptr<dx12::CD3D12FrameManager> m_frameManager;
  };
  
}
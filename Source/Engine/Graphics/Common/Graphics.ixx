module;
#include <Windows.h>
export module Engine.Graphics;
import Engine.Graphics.Renderer;
import Engine.Graphics.ResourceManager;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Foundation.CoreTypes;
import <memory>;


namespace gfx
{
  export class CGraphics
  {
  public:
    CGraphics(HWND windowHandle, int32 width, int32 height, bool startFullscreen);

    void drawFrame();

    CResourceManager& resourceManager() { return *m_resourceManager;}
    const CResourceManager& resourceManager() const { return *m_resourceManager;}
    
  private:
    FUniquePtr<dx12::CD3D12DeviceManager> m_deviceManager;
    FUniquePtr<CRenderer> m_renderer;
    FUniquePtr<CResourceManager> m_resourceManager;
  };
}
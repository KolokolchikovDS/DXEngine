module;
#include <Windows.h>
export module Engine.Graphics.GraphicsEngine;
import Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Graphics.GraphicsEngine.Renderer;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Foundation.CoreTypes;

import <memory>;

namespace gfx
{
  export class CGraphicsEngine
  {
  public:
    CGraphicsEngine(HWND windowHandle, int32 width, int32 height, bool startFullscreen);

    void drawFrame();
  
  private:
    FUniquePtr<dx12::CD3D12DeviceManager> m_deviceManager;
    FUniquePtr<CRenderer> m_renderer;
    FUniquePtr<CAllocatedMeshManager> m_meshManager;
  };
  
}
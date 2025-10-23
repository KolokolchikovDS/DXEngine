module;
#include <Windows.h>
export module Engine.Graphics.GraphicsEngine.GraphicsEngine;
import Engine.Graphics.GraphicsEngine.RenderGraph;
import Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;
import <memory>;

namespace gfx
{
  export class CGraphicsEngine
  {
  public:
    CGraphicsEngine(HWND windowHandle, int32 width, int32 height, bool startFullscreen);

    void drawFrame();
    void onWindowSizeChanged(int32 width, int32 height);

  private:
    FUniquePtr<dx12::CD3D12DeviceManager> m_deviceManager;
    FUniquePtr<dx12::CD3D12FrameManager> m_frameManager;
    FUniquePtr<CRenderGraph> m_renderGraph;
    FUniquePtr<CAllocatedMeshManager> m_meshManager;
    
    EventHandler<int32, int32> m_windowsResizedEvent;
  };
  
}
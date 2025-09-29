module;
#include <Windows.h>
export module Engine.Graphics.GraphicsEngine.Renderer;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.GraphicsEngine.RenderGraph;
import Engine.Graphics.GraphicsEngine.MeshManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;
import <memory>;

namespace gfx
{
  export class CRenderer
  {
  public:
    CRenderer(HWND windowHandle, int32 width, int32 height, bool startFullscreen);

    void drawFrame();
    void onWindowSizeChanged(int32 width, int32 height);

  private:
    FUniquePtr<dx12::CD3D12DeviceManager> m_pDeviceManager;
    FUniquePtr<dx12::CD3D12FrameManager> m_pFrameManager;
    FUniquePtr<CRenderGraph> m_pRenderGraph;
    FUniquePtr<CMeshManager> m_pMeshManager;
    
    EventHandler<int32, int32> m_windowsResizedEvent;
  };
  
}
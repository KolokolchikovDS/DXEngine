module;
#include <Windows.h>
export module Engine.Graphics.Renderer;

import Engine.Graphics.RenderGraph;
import Engine.Graphics.Core.Types;
import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.RHI.DX12.NativeQueue;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;
import Engine.Foundation.RenderTypes;

namespace gfx
{
  export class CRenderer
  {
  public:
    CRenderer(dx12::CD3D12DeviceManager& device, HWND windowHandle, int32 width, int32 height, bool startFullscreen);
    
    void drawFrame(dx12::CD3D12GraphicsQueue&, SMeshBuffers, const FVector<core::SRenderItem>&);

    void onWindowSizeChanged(int32 width, int32 height);

  private:
    FUniquePtr<dx12::CD3D12FrameManager> m_frameManager;
    FUniquePtr<CRenderGraph> m_renderGraph;

    EventHandler<int32, int32> m_windowsResizedEvent;
  };
}
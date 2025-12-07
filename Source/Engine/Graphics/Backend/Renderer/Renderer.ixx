module;
#include <Windows.h>
#include <nvrhi/nvrhi.h>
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


    // returns current index buffer
    int8 beginFrame();

    void drawFrame(
        SMeshBuffers,
        nvrhi::BufferHandle,
        const FVector<SRenderItem>&,
        const SFrameConstants&);

    void endFrame(dx12::CD3D12GraphicsQueue&);

    void onWindowSizeChanged(int32 width, int32 height);

    const dx12::CD3D12FrameManager& frameManager() const { return m_frameManager; }

  private:
    dx12::CD3D12FrameManager m_frameManager;
    CRenderGraph m_renderGraph;
    EventHandler<int32, int32> m_windowsResizedEvent;
  };
}
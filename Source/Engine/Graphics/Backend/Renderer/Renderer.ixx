module;
#include <Windows.h>
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Renderer;

import Engine.Graphics.RenderGraph;
import Engine.Graphics.Core.Types;
import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.RHI.DX12.NativeQueue;
import Engine.Graphics.RHI.DX12.PipelineStats;
import Engine.Graphics.Resources.Buffers.Manager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;
import Engine.Foundation.RenderTypes;

namespace gfx
{
  export class CRenderer
  {
  public:
    CRenderer(
        dx12::CD3D12DeviceManager& device,
        HWND windowHandle,
        int32 width,
        int32 height,
        bool startFullscreen,
        const CGpuBuffersManager& buffManager);

    // returns current index buffer
    int8 beginFrame();

    void drawFrame(SRenderResources& resources, const SRenderFrameContext& context, uint32);

    void endFrame(dx12::CD3D12GraphicsQueue&);

    void onWindowSizeChanged(int32 width, int32 height);

    const dx12::CD3D12FrameManager& frameManager() const { return m_frameManager; }

    const core::SPipelineStatistics& stats() const noexcept { return m_pipelineStats.stats(); }

  private:
    dx12::CD3D12FrameManager m_frameManager;
    CRenderGraph m_renderGraph;
    EventHandler<int32, int32> m_windowsResizedEvent;
    dx12::CD3D12PipelineStats m_pipelineStats;
    nvrhi::DeviceHandle m_device;
    int8 m_frameIndex = 0;
  };
}
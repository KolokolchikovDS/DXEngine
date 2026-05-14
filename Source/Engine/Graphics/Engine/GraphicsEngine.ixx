module;
#include <Windows.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.Engine;

import Engine.Graphics.Renderer;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.Resources.Buffers.Manager;
import Engine.Graphics.Core.Types;
import Engine.Graphics.Core.GpuProfiler;

import Engine.Runtime.Gameplay.Ecs.Scene;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.TextTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Render.Batch;
import Engine.Foundation.CpuProfiler;


namespace gfx
{
  export class CGraphicsEngine
  {
  public:
    CGraphicsEngine(HWND windowHandle, int32 width, int32 height, bool startFullscreen)
      : m_buffersManager{m_deviceManager.rhiDevice()},
        m_renderer{m_deviceManager, windowHandle, width, height, startFullscreen, m_buffersManager}
    {
      m_instancedBatches.reserve(512);
    }

    void draw(const ecs::CScene&, const FVector<core::CharacterRenderInfo>&, const FVector<DebugLineRenderItem>&);

    CGpuBuffersManager& gpuBuffersManager() noexcept { return m_buffersManager; }
    const CGpuBuffersManager& gpuBuffersManager() const noexcept { return m_buffersManager; }
    const core::PipelineStatistics& gfxStats() const noexcept { return m_renderer.stats(); }

  private:
    void beginFrame() noexcept;
    void updateResources(const ecs::CScene&, const FVector<core::CharacterRenderInfo>&, const FVector<DebugLineRenderItem>&);
    void drawImpl(const ecs::CScene&, const FVector<core::CharacterRenderInfo>&, const FVector<DebugLineRenderItem>&);

    void updateInstancedBatchesPayload(const ecs::CScene&);

    dx12::CD3D12DeviceManager m_deviceManager;
    CGpuBuffersManager m_buffersManager;
    CRenderer m_renderer;

    size_t m_currFrameIndex = 0;
    FVector<InstancedBatchPayload> m_instancedBatches;
  };
}
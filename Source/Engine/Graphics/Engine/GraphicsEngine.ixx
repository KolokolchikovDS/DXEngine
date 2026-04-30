module;
#include <Windows.h>
export module Engine.Graphics.Engine;

import Engine.Graphics.Renderer;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.Resources.Buffers.Manager;
import Engine.Graphics.Core.Types;
import Engine.Graphics.Resources.Buffers.GpuMesh;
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
    }

    void draw(
        const ecs::CScene& scene,
        const FVector<core::SCharacterRenderInfo>& text,
        const FVector<core::SDebugLineRenderItem>& linesQueue);


    CGpuBuffersManager& gpuBuffersManager() noexcept { return m_buffersManager; }
    const CGpuBuffersManager& gpuBuffersManager() const noexcept { return m_buffersManager; }
    const core::SPipelineStatistics& gfxStats() const noexcept { return m_renderer.stats(); }

  private:
    void beginFrame() noexcept;
    
    void updateResources(
        const ecs::CScene&,
        const FVector<core::SCharacterRenderInfo>&,
        const FVector<core::SDebugLineRenderItem>&);
    
    void drawImpl(
        const ecs::CScene&,
        const FVector<core::SCharacterRenderInfo>&,
        const FVector<core::SDebugLineRenderItem>&);


    dx12::CD3D12DeviceManager m_deviceManager;
    CGpuBuffersManager m_buffersManager;
    CRenderer m_renderer;

    size_t m_currentIndex = 0;
  };
}
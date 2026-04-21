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

    void beginFrame() noexcept
    {
      core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

      m_currentIndex = m_renderer.beginFrame();
    }

    void updateGfxResources(
        const ecs::CScene& scene,
        const FVector<core::SCharacterRenderInfo>& text,
        const FVector<core::SDebugLineRenderItem>& linesQueue)
    {
      auto& instanceBuffers = m_buffersManager.instanceBuffers();

      const auto& renderQueue = scene.renderQueue();
      const auto& matrices    = renderQueue.matrices();

      auto cmdList = m_deviceManager.rhiDevice()->createCommandList();
      cmdList->open();
      {
        ProfileGpuCmdList pf{cmdList, __FUNCTION__, c_gpuColor};
      
        instanceBuffers.instanceDataBuffer.updateBufferData(cmdList, m_currentIndex, matrices.data(), matrices.size());
        m_buffersManager.textBuffers().textRenderQueueBuffer.updateBufferData(cmdList, m_currentIndex, text);
        m_buffersManager.debugBuffer().linesRenderQueue.updateBufferData(cmdList, m_currentIndex, linesQueue);
      }

      cmdList->close();
      m_deviceManager.rhiDevice()->executeCommandList(cmdList);
    }

    void draw(const ecs::CScene& scene, const FVector<core::SCharacterRenderInfo>& text, const FVector<core::SDebugLineRenderItem>& linesQueue)
    {
      core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

      const auto& renderQueue     = scene.renderQueue();
      const auto& instanceBuffers = m_buffersManager.instanceBuffers();

      SRenderResources resources;
      resources.indexBuffer           = m_buffersManager.meshBuffer().indexBuffer();
      resources.vertexBuffer          = m_buffersManager.meshBuffer().vertexBuffer();
      resources.instanceDataBuffer    = instanceBuffers.instanceDataBuffer.gpuBuffer(m_currentIndex);
      resources.instanceIndexesBuffer = instanceBuffers.instanceIndicesBuffer.gpuBuffer(m_currentIndex);
      resources.debugLineRenderQueue  = m_buffersManager.debugBuffer().linesRenderQueue.gpuBuffer(m_currentIndex);

      SRenderFrameContext context;
      context.batches         = renderQueue.batches();
      context.frameConstants  = scene.frameConstants();
      context.text.glyphCount = static_cast<int32>(text.size());

      m_renderer.drawFrame(resources, context, static_cast<uint32>(linesQueue.size()));

      m_renderer.endFrame(m_deviceManager.graphicQueue());
    }

    CGpuBuffersManager& gpuBuffersManager() noexcept { return m_buffersManager; }
    const CGpuBuffersManager& gpuBuffersManager() const noexcept { return m_buffersManager; }
    const core::SPipelineStatistics& gfxStats() const noexcept { return m_renderer.stats(); }

  private:
    dx12::CD3D12DeviceManager m_deviceManager;
    CGpuBuffersManager m_buffersManager;
    CRenderer m_renderer;

    size_t m_currentIndex = 0;
  };
}
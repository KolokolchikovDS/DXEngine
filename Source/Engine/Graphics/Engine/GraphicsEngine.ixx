module;
#include <Windows.h>
export module Engine.Graphics.Engine;

import Engine.Graphics.Renderer;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.RenderFrontend;
import Engine.Graphics.Resources.Buffers.Manager;
import Engine.Graphics.Core.Types;
import Engine.Graphics.Resources.Buffers.GpuMesh;

import Engine.Runtime.Gameplay.Scene;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.TextTypes;
import Engine.Foundation.RenderTypes;


namespace gfx
{
  export class CGraphicsEngine
  {
  public:
    CGraphicsEngine(HWND windowHandle, int32 width, int32 height, bool startFullscreen)
      : m_buffersManager{m_deviceManager.rhiDevice()},
        m_renderer{m_deviceManager, windowHandle, width, height, startFullscreen, m_buffersManager}
    { }

    void draw(const gameplay::CScene& scene, const FVector<core::SCharacterRenderInfo>& text, const FVector<SDebugLineRenderItem>& linesQueue)
    {
      const auto bufferIndex = m_renderer.beginFrame();

      // update buffers
      auto& instanceBuffers = m_buffersManager.instanceBuffers();
      instanceBuffers.instanceDataBuffer.updateBufferData(bufferIndex, scene.gpuInstanceData()); // TODO: need update this before drawing scene
      instanceBuffers.instanceIndicesBuffer.updateBufferData(bufferIndex, allRenderableObjectsInstanceId(scene)); // TODO: need update this before drawing scene
      
      m_buffersManager.textBuffers().textRenderQueueBuffer.updateBufferData(bufferIndex, text);

      m_buffersManager.debugBuffer().linesRenderQueue.updateBufferData(bufferIndex, linesQueue);
      // render
      SRenderResources resources;
      resources.indexBuffer = m_buffersManager.meshBuffer().indexBuffer();
      resources.vertexBuffer = m_buffersManager.meshBuffer().vertexBuffer();
      resources.instanceDataBuffer =  instanceBuffers.instanceDataBuffer.gpuBuffer(bufferIndex);
      resources.instanceIndexesBuffer = instanceBuffers.instanceIndicesBuffer.gpuBuffer(bufferIndex);
      resources.debugLineRenderQueue = m_buffersManager.debugBuffer().linesRenderQueue.gpuBuffer(bufferIndex);
      
      SRenderFrameContext context;
      context.batches = createRenderBatches(scene);
      context.frameConstants = createFrameConstants(scene, m_renderer.frameManager().currentFrameBufferDimensions());
      //context.text.bounds = text.bounds;
      context.text.glyphCount = text.size();
      
      m_renderer.drawFrame(resources, context, linesQueue.size());

      m_renderer.endFrame(m_deviceManager.graphicQueue());
    }

    CGpuBuffersManager& gpuBuffersManager() noexcept { return m_buffersManager; }
    const CGpuBuffersManager& gpuBuffersManager() const noexcept { return m_buffersManager; }

    const core::SPipelineStatistics& gfxStats() const noexcept {return  m_renderer.stats(); }
  
  private:
    dx12::CD3D12DeviceManager m_deviceManager;
    CGpuBuffersManager m_buffersManager; // TODO: should be moved to CRenderer
    CRenderer m_renderer;

  };
}
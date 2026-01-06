module;
#include <Windows.h>
export module Engine.GraphicsEngine;

import Engine.Graphics.Renderer;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.RenderFrontend;
import Engine.Graphics.Resources.Buffers.Manager;
import Engine.Graphics.Core.Types;
import Engine.Graphics.Resources.Buffers.GpuMesh;

import Engine.Runtime.Gameplay.Scene;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export class CGraphicsEngine
  {
  public:
    CGraphicsEngine(HWND windowHandle, int32 width, int32 height, bool startFullscreen)
      : m_buffersManager{m_deviceManager.rhiDevice()},
        m_renderer{m_deviceManager, windowHandle, width, height, startFullscreen, m_buffersManager}
    { }

    void drawScene(const gameplay::CScene& scene)
    {
      const auto bufferIndex = m_renderer.beginFrame();

      auto& instanceBuffers = m_buffersManager.instanceBuffers();
      instanceBuffers.instanceDataBuffer.updateBufferData(bufferIndex, scene.gpuInstanceData()); // TODO: need update this before drawing scene
      instanceBuffers.instanceIndicesBuffer.updateBufferData(bufferIndex, allRenderableObjectsInstanceId(scene)); // TODO: need update this before drawing scene

      SRenderResources resources;
      resources.indexBuffer = m_buffersManager.meshBuffer().indexBuffer();
      resources.vertexBuffer = m_buffersManager.meshBuffer().vertexBuffer();
      resources.instanceDataBuffer =  instanceBuffers.instanceDataBuffer.gpuBuffer(bufferIndex);
      resources.instanceIndexesBuffer = instanceBuffers.instanceIndicesBuffer.gpuBuffer(bufferIndex);

      SRenderFrameContext context;
      context.batches = createRenderBatches(scene);
      context.frameConstants = createFrameConstants(scene, m_renderer.frameManager().currentFrameBufferDimensions());
      
      m_renderer.drawFrame(resources, context);

      m_renderer.endFrame(m_deviceManager.graphicQueue());
    }

    CGpuBuffersManager& gpuBuffersManager() noexcept { return m_buffersManager; }
    const CGpuBuffersManager& gpuBuffersManager() const noexcept { return m_buffersManager; }
  
  private:
    dx12::CD3D12DeviceManager m_deviceManager;
    CGpuBuffersManager m_buffersManager; // TODO: should be moved to CRenderer
    CRenderer m_renderer;

  };
}
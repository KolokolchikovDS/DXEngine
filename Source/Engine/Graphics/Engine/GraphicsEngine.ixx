module;
#include <Windows.h>
export module Engine.GraphicsEngine;

import Engine.Graphics.Renderer;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.RenderFrontend;
import Engine.Graphics.Resources.Buffers.Manager;
import Engine.Graphics.InstanceDataManager;
import Engine.Graphics.InstanceIndicesBuffer;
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
      : m_renderer{m_deviceManager, windowHandle, width, height, startFullscreen},
        m_buffersManager{m_deviceManager.rhiDevice()},
        m_instanceDataManager{m_deviceManager.rhiDevice()},
        m_instanceIndicesBuffer{m_deviceManager.rhiDevice()}
    {
    }

    void drawScene(const gameplay::CScene& scene)
    {
      const auto bufferIndex = m_renderer.beginFrame();

      m_instanceDataManager.updateInstanceData(bufferIndex, scene.gpuInstanceData());
      
      m_instanceIndicesBuffer.updateInstanceIndices(bufferIndex, allRenderableObjectsInstanceId(scene));

      SRenderResources resources;
      resources.indexBuffer = m_buffersManager.gpuMeshBuffer().indexBuffer();
      resources.vertexBuffer = m_buffersManager.gpuMeshBuffer().vertexBuffer();
      resources.instanceDataBuffer = m_instanceDataManager.gpuBuffer(bufferIndex);
      resources.instanceIndexesBuffer = m_instanceIndicesBuffer.gpuBuffer(bufferIndex);

      SRenderFrameContext context;
      context.batches = createRenderBatches(scene);
      context.frameConstants = createFrameConstants(scene, m_renderer.frameManager().currentFrameBufferDimensions());
      
      m_renderer.drawFrame(resources, context);

      m_renderer.endFrame(m_deviceManager.graphicQueue());
    }

    CGpuMeshBuffer& geoManager() noexcept { return m_buffersManager.gpuMeshBuffer(); }
    const CGpuMeshBuffer& geoManager() const noexcept { return m_buffersManager.gpuMeshBuffer(); }
    
    CInstanceDataManager& instanceDataManager() { return m_instanceDataManager; }

  private:
    dx12::CD3D12DeviceManager m_deviceManager;
    CRenderer m_renderer;
    CGpuBuffersManager m_buffersManager;
    CInstanceDataManager m_instanceDataManager;
    CInstanceIndicesBuffer m_instanceIndicesBuffer;
  };
}
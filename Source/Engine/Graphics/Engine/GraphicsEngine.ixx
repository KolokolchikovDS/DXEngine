module;
#include <Windows.h>
export module Engine.GraphicsEngine;

import Engine.Graphics.Renderer;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.RenderFrontend;
import Engine.Graphics.GeometryManager;
import Engine.Graphics.InstanceDataManager;
import Engine.Graphics.InstanceIndicesBuffer;
import Engine.Graphics.Core.Types;

import Engine.Runtime.Scene;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export class CGraphicsEngine
  {
  public:
    CGraphicsEngine(HWND windowHandle, int32 width, int32 height, bool startFullscreen)
      : m_renderer{m_deviceManager, windowHandle, width, height, startFullscreen},
        m_geometryManager{m_deviceManager.rhiDevice()},
        m_instanceDataManager{m_deviceManager.rhiDevice()},
        m_instanceIndicesBuffer{m_deviceManager.rhiDevice()}
    {
    }

    void drawScene(const scene::CScene& scene)
    {
      const auto bufferIndex = m_renderer.beginFrame();

      m_instanceDataManager.updateInstanceData(bufferIndex, scene.gpuInstanceData());
      
      m_instanceIndicesBuffer.updateInstanceIndices(bufferIndex, allRenderableObjectsInstanceId(scene));

      SRenderResources resources;
      resources.indexBuffer = m_geometryManager.indexBuffer();
      resources.vertexBuffer = m_geometryManager.vertexBuffer();
      resources.instanceDataBuffer = m_instanceDataManager.gpuBuffer(bufferIndex);
      resources.instanceIndexesBuffer = m_instanceIndicesBuffer.gpuBuffer(bufferIndex);

      SRenderFrameContext context;
      context.batches = createRenderBatches(scene);
      context.frameConstants = createFrameConstants(scene, m_renderer.frameManager().currentFrameBufferDimensions());
      
      m_renderer.drawFrame(std::move(resources), std::move(context));

      m_renderer.endFrame(m_deviceManager.graphicQueue());
    }

    CGeometryManager& geoManager() { return m_geometryManager; }
    CInstanceDataManager& instanceDataManager() { return m_instanceDataManager; }

  private:
    dx12::CD3D12DeviceManager m_deviceManager;
    CRenderer m_renderer;
    CGeometryManager m_geometryManager;
    CInstanceDataManager m_instanceDataManager;
    CInstanceIndicesBuffer m_instanceIndicesBuffer;
  };
}
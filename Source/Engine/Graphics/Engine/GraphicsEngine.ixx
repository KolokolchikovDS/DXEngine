module;
#include <Windows.h>
export module Engine.GraphicsEngine;

import Engine.Graphics.Renderer;
import Engine.Graphics.GpuBuffersManager;
import Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.RenderFrontend;

import Engine.Runtime.Scene;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export class CGraphicsEngine
  {
  public:
    CGraphicsEngine(HWND windowHandle, int32 width, int32 height, bool startFullscreen)
      : m_renderer{m_deviceManager, windowHandle, width, height, startFullscreen},
        m_bufferManager{m_deviceManager.rhiDevice()}
    {
    }

    void drawFrame(const scene::CScene& scene)
    {
      const auto items = prepareScene(scene);
      m_renderer.drawFrame(m_deviceManager.graphicQueue(), m_bufferManager.geometryManager().staticGeometryBuffers(), items);
    }

    CGpuBuffersManager& bufferManager() { return m_bufferManager; }
    const CGpuBuffersManager& bufferManager() const { return m_bufferManager; }

  private:
    dx12::CD3D12DeviceManager m_deviceManager;
    CRenderer m_renderer;
    CGpuBuffersManager m_bufferManager;
  };
}
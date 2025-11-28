module;
#include <Windows.h>
export module Engine.GraphicsEngine;

import Engine.Graphics.Renderer;
import Engine.Graphics.GpuBuffersManager;
import Engine.Graphics.RHI.DX12.DeviceManager;

import Engine.Runtime.Scene;

import Engine.Foundation.CoreTypes;


namespace gfx
{
  export class CGraphicsEngine
  {
  public:
    CGraphicsEngine(HWND windowHandle, int32 width, int32 height, bool startFullscreen);

    void drawFrame(const scene::CScene&);

    CGpuBuffersManager& bufferManager() { return *m_bufferManager;}
    const CGpuBuffersManager& bufferManager() const { return *m_bufferManager;}
    
  private:
    FUniquePtr<dx12::CD3D12DeviceManager> m_deviceManager;
    FUniquePtr<CRenderer> m_renderer;
    FUniquePtr<CGpuBuffersManager> m_bufferManager;
  };
}
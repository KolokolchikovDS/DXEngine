module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Resources.Buffers.Manager;

import Engine.Graphics.Resources.Buffers.GpuMesh;

import Engine.Graphics.Core.Types;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;


namespace gfx
{
  export class CGpuBuffersManager
  {
  public:
    explicit CGpuBuffersManager(nvrhi::IDevice* pDevice)
      : m_device(pDevice)
    {
      m_gpuMeshBuffer = makeUniquePtr<CGpuMeshBuffer>(m_device);
    }

    CGpuMeshBuffer& gpuMeshBuffer() noexcept { return *m_gpuMeshBuffer; }
    const CGpuMeshBuffer& gpuMeshBuffer() const noexcept { return *m_gpuMeshBuffer; }

    

  private:
    nvrhi::DeviceHandle m_device;
    FUniquePtr<CGpuMeshBuffer> m_gpuMeshBuffer;
  };
}
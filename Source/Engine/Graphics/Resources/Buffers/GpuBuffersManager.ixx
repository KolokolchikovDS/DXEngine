module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Resources.Buffers.Manager;

import Engine.Graphics.Resources.Buffers.GpuMesh;
import Engine.Graphics.Resources.Utils;

import Engine.Graphics.Core.Types;

import Engine.Foundation.InstanceId;
import Engine.Foundation.Constants;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;


namespace gfx
{
  export class CGpuBuffersManager
  {
  public:
    using InstanceDataBuffer    = CStructuredBuffer<core::SGpuInstanceData, core::c_numFrameBuffers, core::c_maxInstances>;
    using InstanceIndicesBuffer = CStructuredBuffer<core::CInstanceId, core::c_numFrameBuffers, core::c_maxInstances>;


    explicit CGpuBuffersManager(nvrhi::IDevice* pDevice)
      : m_device{pDevice},
        m_gpuMeshBuffer{pDevice},
        m_instanceDataBuffer{m_device, "InstanceData"},
        m_instanceIndicesBuffer{m_device, "InstanceIndices"}
    {
    }

    CGpuMeshBuffer& gpuMeshBuffer() noexcept { return m_gpuMeshBuffer; }
    const CGpuMeshBuffer& gpuMeshBuffer() const noexcept { return m_gpuMeshBuffer; }

    InstanceDataBuffer& instanceDataBuffer() noexcept { return m_instanceDataBuffer; }
    const InstanceDataBuffer& instanceDataBuffer() const noexcept { return m_instanceDataBuffer; }

    InstanceIndicesBuffer& instanceIndicesBuffer() noexcept { return m_instanceIndicesBuffer; }
    const InstanceIndicesBuffer& instanceIndicesBuffer() const noexcept { return m_instanceIndicesBuffer; }

  private:
    nvrhi::DeviceHandle m_device;

    CGpuMeshBuffer m_gpuMeshBuffer;
    InstanceDataBuffer m_instanceDataBuffer;
    InstanceIndicesBuffer m_instanceIndicesBuffer;
  };
}
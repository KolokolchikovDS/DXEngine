module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.InstanceIndicesBuffer;

import Engine.Graphics.Resources.Utils;

import Engine.Foundation.CoreTypes;
import Engine.Graphics.Core.Types;
import Engine.Foundation.Constants;
import Engine.Foundation.InstanceId;


namespace gfx
{
  export class CInstanceIndicesBuffer
  {
  public:
    explicit CInstanceIndicesBuffer(nvrhi::IDevice* device)
      : m_device{device}
    {
      for (int i = 0; i < core::c_numFrameBuffers; ++i)
      {
        m_uploadBuffers[i] = createUploadBuffer<core::CInstanceId>(m_device, core::c_maxInstances, "InstanceIndicesUploadBuffer");
        m_gpuBuffers[i]    = createGpuStructuredBuffer<core::CInstanceId>(m_device, core::c_maxInstances, "InstanceIndicesStructuredBuffer");
      }
    }

    void updateInstanceIndices(int8 bufferIndex, const FVector<core::CInstanceId>& data)
    {
      assert(bufferIndex >= 0 && bufferIndex < 3);
      assert(data.size() < core::c_maxInstances);
      
      updateGpuBuffer<core::CInstanceId>(
          m_device,
          m_uploadBuffers[bufferIndex],
          m_gpuBuffers[bufferIndex],
          data.data(),
          data.size());
    }

    nvrhi::BufferHandle gpuBuffer(int8 index) const noexcept { return m_gpuBuffers[index];}

  private:
    nvrhi::IDevice* m_device;

    FArray<nvrhi::BufferHandle, core::c_numFrameBuffers> m_uploadBuffers;
    FArray<nvrhi::BufferHandle, core::c_numFrameBuffers> m_gpuBuffers;
  };
}
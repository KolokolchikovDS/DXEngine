module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.InstanceIndicesBuffer;

import Engine.Graphics.Utils;

import Engine.Foundation.CoreTypes;
import Engine.Graphics.Core.Types;
import Engine.Foundation.Constants;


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
        m_uploadBuffers[i] = createUploadBuffer<SInstanceIndex>(m_device, core::c_maxInstances, "InstanceIndicesUploadBuffer");
        m_gpuBuffers[i]    = createGpuStructuredBuffer<SInstanceIndex>(m_device, core::c_maxInstances, "InstanceIndicesStructuredBuffer");
      }
    }

    void updateInstanceIndices(int8 bufferIndex, const FVector<SInstanceIndex>& data)
    {
      
    }

  private:
    nvrhi::IDevice* m_device;

    FArray<nvrhi::BufferHandle, core::c_numFrameBuffers> m_uploadBuffers;
    FArray<nvrhi::BufferHandle, core::c_numFrameBuffers> m_gpuBuffers;
  };
}
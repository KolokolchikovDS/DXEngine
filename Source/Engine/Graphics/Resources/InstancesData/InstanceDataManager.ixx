module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.InstanceDataManager;
import :IndexManager;

import Engine.Graphics.Resources.Utils;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Constants;
import Engine.Foundation.Math;
import Engine.Foundation.InstanceId;
import Engine.Foundation.RenderTypes;


namespace gfx
{
  export class CInstanceDataManager
  {
  public:
    explicit CInstanceDataManager(nvrhi::IDevice* device)
  : m_device{device}
    {
      for (int i = 0; i < core::c_numFrameBuffers; ++i)
      {
        m_uploadBuffers[i] = createUploadBuffer<core::SGpuInstanceData>(m_device, core::c_maxInstances, "InstanceDataUploadBuffer");
        m_gpuBuffers[i] = createGpuStructuredBuffer<core::SGpuInstanceData>(m_device, core::c_maxInstances, "InstanceDataGpuStructuredBuffer");
      }
    }

    core::CInstanceId reserveInstanceIndex() noexcept
    {
      return m_indexManager.nextIndex();
    }
    
    void releaseIndex(core::CInstanceId id)
    {
      m_indexManager.releaseIndex(id);
    }

    
    void updateInstanceData(int8 bufferIndex, const FVector<core::SGpuInstanceData>& data)
    {
      assert(bufferIndex >= 0 && bufferIndex < 3);
      assert(data.size() < core::c_maxInstances);

      updateGpuBuffer<core::SGpuInstanceData>(
          m_device,
          m_uploadBuffers[bufferIndex],
          m_gpuBuffers[bufferIndex],
          data.data(),
          data.size());
    }
    
    nvrhi::BufferHandle gpuBuffer(int8 index) const noexcept { return m_gpuBuffers[index];}
    
  private:
    nvrhi::DeviceHandle m_device;
    FArray<nvrhi::BufferHandle, core::c_numFrameBuffers> m_uploadBuffers;
    FArray<nvrhi::BufferHandle, core::c_numFrameBuffers> m_gpuBuffers;
    CInstanceIndexManager m_indexManager;
  };
}
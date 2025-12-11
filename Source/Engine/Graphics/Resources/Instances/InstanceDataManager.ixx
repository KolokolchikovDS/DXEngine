module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.InstanceDataManager;
import :IndexManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Constants;
import Engine.Foundation.Math;
import Engine.Foundation.InstanceId;
import Engine.Foundation.RenderTypes;


namespace gfx
{
  constexpr int32 c_defaultBufferSize = 500'000;


  export class CInstanceDataManager
  {
  public:
    explicit CInstanceDataManager(nvrhi::IDevice* device);

    core::CInstanceId reserveInstanceIndex() noexcept;
    void releaseIndex(core::CInstanceId);
    
    void updateInstanceData(int8 index, const FVector<core::SGpuInstanceData>& data);
    
    nvrhi::BufferHandle gpuBuffer(int8 index) const noexcept { return m_gpuBuffers[index];}
    
  private:
    nvrhi::BufferHandle createUploadBuffer() const;
    nvrhi::BufferHandle createGpuBuffer() const;


    nvrhi::DeviceHandle m_device;

    FArray<nvrhi::BufferHandle, core::c_numFrameBuffers> m_uploadBuffers;
    FArray<nvrhi::BufferHandle, core::c_numFrameBuffers> m_gpuBuffers;
    
    CInstanceIndexManager m_indexManager;
  };
}
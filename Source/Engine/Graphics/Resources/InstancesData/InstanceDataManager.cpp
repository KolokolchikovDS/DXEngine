module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.InstanceDataManager;

import Engine.Graphics.Utils;

import Engine.Foundation.RenderTypes;


gfx::CInstanceDataManager::CInstanceDataManager(nvrhi::IDevice* device)
  : m_device{device}
{
  for (int i = 0; i < core::c_numFrameBuffers; ++i)
  {
    m_uploadBuffers[i] = createUploadBuffer<core::SGpuInstanceData>(m_device, core::c_maxInstances, "InstanceDataUploadBuffer");
    m_gpuBuffers[i] = createGpuStructuredBuffer<core::SGpuInstanceData>(m_device, core::c_maxInstances, "InstanceDataGpuStructuredBuffer");
  }
}

core::CInstanceId gfx::CInstanceDataManager::reserveInstanceIndex() noexcept
{
  return m_indexManager.nextIndex();
}

void gfx::CInstanceDataManager::releaseIndex(core::CInstanceId id)
{
  m_indexManager.releaseIndex(id);
}

void gfx::CInstanceDataManager::updateInstanceData(int8 bufferIndex, const FVector<core::SGpuInstanceData>& dataVec)
{
  assert(bufferIndex >= 0 && bufferIndex < 3);
  assert(dataVec.size() < core::c_maxInstances);

  updateGpuBuffer<FVector<core::SGpuInstanceData>::value_type>(
      m_device,
      m_uploadBuffers[bufferIndex],
      m_gpuBuffers[bufferIndex],
      dataVec.data(),
      dataVec.size());
}
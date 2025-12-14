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
    m_uploadBuffers[i] = createUploadBuffer();
    m_gpuBuffers[i]    = createGpuBuffer();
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
  assert(index >= 0 && index < 3);
  assert(dataVec.size() < c_defaultBufferSize);

  auto pBuffer = m_device->mapBuffer(m_uploadBuffers[bufferIndex], nvrhi::CpuAccessMode::Write);
  assert(pBuffer);
  memcpy(pBuffer, dataVec.data(), dataVec.size() * sizeof(FVector<core::SGpuInstanceData>::value_type));
  m_device->unmapBuffer(m_uploadBuffers[bufferIndex]);

  auto commandList = m_device->createCommandList();
  commandList->open();

  commandList->copyBuffer(
      m_gpuBuffers[bufferIndex],
      0,
      m_uploadBuffers[bufferIndex],
      0,
      dataVec.size() * sizeof(FVector<core::SGpuInstanceData>::value_type));
  
  commandList->close();

  m_device->executeCommandList(commandList); // TODO: Return CommandList instead of executing
}

nvrhi::BufferHandle gfx::CInstanceDataManager::createUploadBuffer() const
{
  return createUploadBuffer<core::SGpuInstanceData>(m_device, core::c_maxInstances, "InstanceDataUploadBuffer");
}

nvrhi::BufferHandle gfx::CInstanceDataManager::createGpuBuffer() const
{
  return createGpuStructuredBuffer<core::SGpuInstanceData>(m_device, core::c_maxInstances, "InstanceDataGpuStructuredBuffer");
}
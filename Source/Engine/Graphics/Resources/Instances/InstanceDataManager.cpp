module;
#include <nvrhi/nvrhi.h>
#include <cstring>
module Engine.Graphics.InstanceDataManager;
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

void gfx::CInstanceDataManager::updateInstanceData(int8 index, const FVector<core::SGpuInstanceData>& dataVec)
{
  assert(index >= 0 && index < 3);
  assert(dataVec.size() < c_defaultBufferSize);

  auto pBuffer = m_device->mapBuffer(m_uploadBuffers[index], nvrhi::CpuAccessMode::Write);
  assert(pBuffer);
  memcpy(pBuffer, dataVec.data(), dataVec.size() * sizeof(FVector<core::SGpuInstanceData>::value_type));
  m_device->unmapBuffer(m_uploadBuffers[index]);
  
  auto commandList = m_device->createCommandList();
  commandList->open();
  
  commandList->copyBuffer(
      m_gpuBuffers[index],
      0,
      m_uploadBuffers[index],
      0,
      dataVec.size() * sizeof(FVector<core::SGpuInstanceData>::value_type));

  //commandList->setBufferState(m_gpuBuffers[index], nvrhi::ResourceStates::ShaderResource);
  commandList->close();
  
  m_device->executeCommandList(commandList); // TODO: Return CommandList instead of executing
}

nvrhi::BufferHandle gfx::CInstanceDataManager::createUploadBuffer() const
{
  nvrhi::BufferDesc uploadDesc;
  uploadDesc.byteSize     = sizeof(core::SGpuInstanceData) * c_defaultBufferSize;
  uploadDesc.debugName    = "InstanceDataUploadBuff";
  uploadDesc.structStride = sizeof(core::SGpuInstanceData);
  uploadDesc.cpuAccess = nvrhi::CpuAccessMode::Write;
  uploadDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::CopySource);
  return m_device->createBuffer(uploadDesc);
}

nvrhi::BufferHandle gfx::CInstanceDataManager::createGpuBuffer() const
{
  nvrhi::BufferDesc gpuDesc;
  gpuDesc.byteSize     = sizeof(core::SGpuInstanceData) * c_defaultBufferSize;
  gpuDesc.structStride = sizeof(core::SGpuInstanceData);
  gpuDesc.debugName    = "InstanceDataVRAM";
  gpuDesc.cpuAccess    = nvrhi::CpuAccessMode::None;
  gpuDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::CopyDest);
  gpuDesc.canHaveUAVs     = true;
  gpuDesc.canHaveRawViews = true;
  return m_device->createBuffer(gpuDesc);
}
module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.InstanceDataManager;
import Engine.Foundation.RenderTypes;


gfx::CInstanceDataManager::CInstanceDataManager(nvrhi::IDevice* device)
  : m_device{device}
{
  for (auto& pBuffer : m_uploadBuffer)
    pBuffer = createUploadBuffer();

  for (int i = 0; i < core::c_numFrameBuffers; ++i)
  {
    m_uploadBuffer[i] = createUploadBuffer();
    m_gpuBuffer[i]    = createGpuBuffer();
  }
}

core::CInstanceId gfx::CInstanceDataManager::reserveInstanceIndex() noexcept
{
  return m_indexManager.nextIndex();
}

void gfx::CInstanceDataManager::updateInstanceData(int8 index, const FVector<core::SCpuInstanceData>& dataVec)
{
  assert(index >= 0 && index < 3);
  assert(dataVec.size() < c_defaultBufferSize);

  auto pBuffer = static_cast<core::SGpuInstanceData*>(m_device->mapBuffer(m_uploadBuffer[index], nvrhi::CpuAccessMode::Write));

  for (const auto& data : dataVec)
    pBuffer[data.id] = data.worldMatrix;

  m_device->unmapBuffer(m_uploadBuffer[index]);
}

nvrhi::BufferHandle gfx::CInstanceDataManager::createUploadBuffer() const
{
  nvrhi::BufferDesc uploadDesc;
  uploadDesc.byteSize     = sizeof(core::SGpuInstanceData) * c_defaultBufferSize;
  uploadDesc.debugName    = "InstanceDataStaging";
  uploadDesc.structStride = sizeof(core::SGpuInstanceData);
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
module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.InstanceDataManager;
import Engine.Foundation.RenderTypes;


gfx::CInstanceDataManager::CInstanceDataManager(nvrhi::IDevice* device)
: m_device{device}
{
  for (auto& pBuffer : m_instanceDataBuffer)
    pBuffer = createBuffer();
}

core::CInstanceId gfx::CInstanceDataManager::reserveInstanceIndex() noexcept
{
  return m_indexManager.nextIndex();
}

void gfx::CInstanceDataManager::updateInstanceData(int8 index, const FVector<core::SCpuInstanceData>& dataVec)
{
  auto pBuffer = static_cast<core::SGpuInstanceData*>(m_device->mapBuffer(m_instanceDataBuffer[index], nvrhi::CpuAccessMode::Write));

  for (const auto& data : dataVec)
    pBuffer[data.id] = data.worldMatix;
    
  m_device->unmapBuffer(m_instanceDataBuffer[index]);
}

nvrhi::BufferHandle gfx::CInstanceDataManager::createBuffer() const
{
  nvrhi::BufferDesc bd;
  bd.structStride = sizeof(core::SGpuInstanceData);
  bd.byteSize     = c_defaultBufferSize * sizeof(core::SGpuInstanceData);
  bd.debugName    = "Instance Data Buffer";

  nvrhi::BufferDesc bufferDesc;
  bufferDesc.byteSize         = sizeof(core::SGpuInstanceData) * c_defaultBufferSize;
  bufferDesc.debugName        = "Instance Data Buffer";
  bufferDesc.structStride     = sizeof(core::SGpuInstanceData);
  bufferDesc.canHaveRawViews  = true;
  bufferDesc.canHaveUAVs      = true;
  bufferDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
  bufferDesc.keepInitialState = true;

  return m_device->createBuffer(bufferDesc);
}
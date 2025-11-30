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

nvrhi::BufferHandle gfx::CInstanceDataManager::createBuffer() const
{
  nvrhi::BufferDesc bd;
  bd.structStride = sizeof(core::SInstanceData);
  bd.byteSize     = c_defaultBufferSize * sizeof(core::SInstanceData);
  bd.debugName    = "Instance Data Buffer";

  nvrhi::BufferDesc bufferDesc;
  bufferDesc.byteSize         = sizeof(core::SInstanceData) * c_defaultBufferSize;
  bufferDesc.debugName        = "Instance Data Buffer";
  bufferDesc.structStride     = sizeof(core::SInstanceData);
  bufferDesc.canHaveRawViews  = true;
  bufferDesc.canHaveUAVs      = true;
  bufferDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
  bufferDesc.keepInitialState = true;

  return m_device->createBuffer(bufferDesc);
}

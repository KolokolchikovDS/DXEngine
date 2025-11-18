module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityIdGenerator;
import Engine.Foundation.Logger;
import <memory>;
import <cassert>;


gfx::CAllocatedMeshManager::CAllocatedMeshManager(nvrhi::IDevice* pDevice)
  : m_device(pDevice)
{
  m_meshAllocator = makeUniquePtr<CMeshBufferAllocator>(m_device);
}

EntityId gfx::CAllocatedMeshManager::registerMesh(const SMeshRawData& data)
{
  const auto id = generateEntityId();
  auto pMesh    = m_meshAllocator->allocateMesh(data, id);
  if (pMesh)
  {
    m_allocatedMeshes.try_emplace(id, std::move(pMesh));
    return id;
  }
  logError("Failed to allocate mesh");
  return c_invalidEntityId;
}

bool gfx::CAllocatedMeshManager::contains(EntityId id) const
{
  return m_allocatedMeshes.contains(id);
}

const gfx::CAllocatedMesh* gfx::CAllocatedMeshManager::allocatedMesh(EntityId id) const
{
  auto it = m_allocatedMeshes.find(id);
  return it != m_allocatedMeshes.end() ? it->second.get() : nullptr;
}
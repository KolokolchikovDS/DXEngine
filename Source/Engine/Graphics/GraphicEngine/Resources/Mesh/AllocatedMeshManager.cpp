module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityIdGenerator;
import <memory>;


gfx::CAllocatedMeshManager::CAllocatedMeshManager(nvrhi::IDevice* pDevice)
  : m_device(pDevice)
{
  m_meshAllocator = makeUniquePtr<CMeshBufferAllocator>(m_device);
}

std::optional<gfx::CAllocatedMeshHandle> gfx::CAllocatedMeshManager::registerMesh(const SMeshRawData& mesh)
{
  const auto id = generateEntityId();
  
  auto pMesh =  m_meshAllocator->allocateMesh(mesh, id);
  
  if (!pMesh)
    return std::nullopt;
  
  m_allocatedMeshes.emplace(id, std::move(pMesh));
  return CAllocatedMeshHandle{id, *this};
}

bool gfx::CAllocatedMeshManager::contains(EntityId id) const
{
  return m_allocatedMeshes.contains(id);
}

const gfx::CAllocatedMesh* gfx::CAllocatedMeshManager::mesh(EntityId id) const
{
  auto it = m_allocatedMeshes.find(id);
  return it != m_allocatedMeshes.end() ? it->second.get() : nullptr; 
}
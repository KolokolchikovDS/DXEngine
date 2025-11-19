module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.MeshId;
import Engine.Foundation.Logger;
import <memory>;
import <cassert>;


gfx::CAllocatedMeshManager::CAllocatedMeshManager(nvrhi::IDevice* pDevice)
  : m_device(pDevice)
{
  m_meshAllocator = makeUniquePtr<CMeshBufferAllocator>(m_device);
}

core::CMeshId gfx::CAllocatedMeshManager::registerMesh(const SMeshRawData& data)
{
  auto pMesh    = m_meshAllocator->allocateMesh(data);
  auto id = pMesh->meshId();
  if (pMesh)
  {
    m_allocatedMeshes.try_emplace(id, std::move(pMesh));
    return id;
  }
  logError("Failed to allocate mesh");
  return core::CMeshId::invalid();
}

bool gfx::CAllocatedMeshManager::contains(core::CMeshId id) const
{
  return m_allocatedMeshes.contains(id);
}

const gfx::CAllocatedMesh* gfx::CAllocatedMeshManager::allocatedMesh(core::CMeshId id) const
{
  auto it = m_allocatedMeshes.find(id);
  return it != m_allocatedMeshes.end() ? it->second.get() : nullptr;
}
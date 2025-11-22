module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.GpuGeometryManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.MeshId;
import Engine.Foundation.Logger;
import <memory>;
import <cassert>;


gfx::CGpuGeometryManager::CGpuGeometryManager(nvrhi::IDevice* pDevice)
  : m_device(pDevice)
{
  m_meshAllocator = makeUniquePtr<CMeshBufferAllocator>(m_device);
}

core::CMeshId gfx::CGpuGeometryManager::registerMesh(const SMeshRawData& data)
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

bool gfx::CGpuGeometryManager::contains(core::CMeshId id) const
{
  return m_allocatedMeshes.contains(id);
}

const gfx::CGpuMesh* gfx::CGpuGeometryManager::allocatedMesh(core::CMeshId id) const
{
  auto it = m_allocatedMeshes.find(id);
  return it != m_allocatedMeshes.end() ? it->second.get() : nullptr;
}
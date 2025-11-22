module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.GeometryManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.IdExport;
import Engine.Foundation.Logger;
import <memory>;
import <cassert>;


gfx::CGeometryManager::CGeometryManager(nvrhi::IDevice* pDevice)
  : m_device(pDevice)
{
  m_meshBuffer = makeUniquePtr<CMeshBuffer>(m_device);
}

core::CGpuMeshId gfx::CGeometryManager::registerMesh(const SMeshRawData& data)
{
  auto pMesh    = m_meshBuffer->allocateMesh(data);
  auto id = pMesh->meshId();
  if (pMesh)
  {
    m_gpuMeshes.emplace(id, std::move(pMesh));
    return id;
  }
  logError("Failed to allocate mesh");
  return core::CGpuMeshId::invalid();
}

bool gfx::CGeometryManager::contains(core::CGpuMeshId id) const
{
  return m_gpuMeshes.contains(id);
}

const gfx::CGpuMesh* gfx::CGeometryManager::allocatedMesh(core::CGpuMeshId id) const
{
  auto it = m_gpuMeshes.find(id);
  return it != m_gpuMeshes.end() ? it->second.get() : nullptr;
}
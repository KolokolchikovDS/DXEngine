module;
#include <nvrhi/nvrhi.h>
#include <Core/CheckMacros.h>
module Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityIdGenerator;
import <memory>;
import <cassert>;


gfx::CAllocatedMeshManager::CAllocatedMeshManager(nvrhi::IDevice* pDevice)
  : m_device(pDevice)
{
  m_meshAllocator = makeUniquePtr<CMeshBufferAllocator>(m_device);
}

gfx::CAllocatedMeshHandle gfx::CAllocatedMeshManager::registerMesh(const SMeshRawData& data)
{
  constexpr int maxAttempts = 100;
  for (int attempt = 0; attempt < maxAttempts; ++attempt)
    if (auto oHandle = tryRegisterMeshUniqueId(data); oHandle.has_value())
      return oHandle.value();
  BROKEN_INVARIANT("Mesh registration failed")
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

std::optional<gfx::CAllocatedMeshHandle> gfx::CAllocatedMeshManager::allocatedMeshHandle(EntityId id) const
{
  if (auto pMesh = allocatedMesh(id))
    return CAllocatedMeshHandle{pMesh->id(), *this};
  return std::nullopt;
}

std::optional<gfx::CAllocatedMeshHandle> gfx::CAllocatedMeshManager::tryRegisterMeshUniqueId(const SMeshRawData& data)
{
  const auto id = generateEntityId();
  auto pMesh    = m_meshAllocator->allocateMesh(data, id);
  CHECK_MSG(pMesh != nullptr, "GPU mesh allocation failed")

  if (auto [it, res] = m_allocatedMeshes.try_emplace(id, std::move(pMesh)); res)
    return CAllocatedMeshHandle{id, *this};
  return std::nullopt;
}
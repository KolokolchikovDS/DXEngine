module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import :AllocatedMesh;
import :MeshBufferAllocator;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.EntityExport;

import <optional>;

namespace gfx
{
  export class CAllocatedMeshManager;
  export class CAllocatedMeshHandle;


  class CAllocatedMeshManager
  {
  public:
    explicit CAllocatedMeshManager(nvrhi::IDevice*);

    CAllocatedMeshHandle registerMesh(const SMeshRawData&);

    bool contains(EntityId) const;
    const CAllocatedMesh* allocatedMesh(EntityId) const;
    std::optional<CAllocatedMeshHandle> allocatedMeshHandle(EntityId) const;

  private:
    std::optional<CAllocatedMeshHandle> tryRegisterMeshUniqueId(const SMeshRawData&);
    nvrhi::DeviceHandle m_device;
    FUniquePtr<CMeshBufferAllocator> m_meshAllocator;
    FHashFlatMap<EntityId, FUniquePtr<CAllocatedMesh>> m_allocatedMeshes;
  };


  class CAllocatedMeshHandle final : public core::IEntityHandle
  {
  public:
    explicit CAllocatedMeshHandle(EntityId id, const CAllocatedMeshManager& meshManager)
      : m_id{id},
        m_allocatedMeshManager{meshManager}
    {
    }

    EntityId id() const override { return m_id; }
    bool exist() const override { return m_allocatedMeshManager.contains(m_id); }
    const core::CEntity* entity() const override { return m_allocatedMeshManager.allocatedMesh(m_id); }
    core::EEntityType type() const override { return core::EEntityType::GpuMesh; }

  private:
    EntityId m_id;
    const CAllocatedMeshManager& m_allocatedMeshManager;
  };
}
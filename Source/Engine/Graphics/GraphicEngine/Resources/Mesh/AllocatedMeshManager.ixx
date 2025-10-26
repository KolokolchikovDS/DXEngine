module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import :AllocatedMesh;
import :MeshBufferAllocator;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.AssetTypes;
import Engine.Foundation.EntityId;
import Engine.Foundation.Entity;
import Engine.Foundation.IResourceHandle;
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


  class CAllocatedMeshHandle final : public core::IResourceHandle
  {
  public:
    explicit CAllocatedMeshHandle(EntityId id, const CAllocatedMeshManager& meshManager)
      : m_id{id},
        m_allocatedMeshManager{meshManager}
    {
    }

    EntityId id() const override { return m_id; }
    bool exist() const override { return m_allocatedMeshManager.contains(m_id); }
    const core::CEntity* resource() const override { return m_allocatedMeshManager.allocatedMesh(m_id); }
    core::EResourceType type() const override { return core::EResourceType::GpuMesh; }
    void clear() override { m_id = c_invalidEntityId; }

  private:
    EntityId m_id;
    const CAllocatedMeshManager& m_allocatedMeshManager;
  };
}
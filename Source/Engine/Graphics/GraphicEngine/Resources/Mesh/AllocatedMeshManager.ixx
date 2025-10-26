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

    std::optional<CAllocatedMeshHandle> registerMesh(const SMeshRawData&, EntityId);

    bool contains(EntityId) const;
    const CAllocatedMesh* mesh(EntityId) const;

  private:
    nvrhi::DeviceHandle m_device;
    FUniquePtr<CMeshBufferAllocator> m_meshAllocator;
    FHashFlatMap<EntityId, FUniquePtr<CAllocatedMesh>> m_allocatedMeshes;
  };


  class CAllocatedMeshHandle final : public core::IResourceHandle
  {
  public:
    explicit CAllocatedMeshHandle(EntityId id, CAllocatedMeshManager& meshManager)
      : m_id{id},
        m_meshManager{meshManager}
    {
    }

    EntityId id() const override { return m_id; }
    bool exist() const override { return m_meshManager.contains(id()); }
    const core::CEntity* resource() const override { return m_meshManager.mesh(id()); }
    core::EResourceType type() const override { return core::EResourceType::GpuMesh; }

    void clear() override
    {
      // TODO: Implement
    }

  private:
    EntityId m_id;
    CAllocatedMeshManager& m_meshManager;
  };
}
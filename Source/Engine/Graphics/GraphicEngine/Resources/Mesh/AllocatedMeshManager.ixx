module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import :AllocatedMesh;
import :MeshBufferAllocator;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.AssetTypes;
import Engine.Foundation.EntityId;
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


  class CAllocatedMeshHandle
  {
  public:
    explicit CAllocatedMeshHandle(EntityId id, CAllocatedMeshManager& meshManager)
      : m_meshId{id},
        m_meshManager{meshManager}
    {
    }

    EntityId id() const noexcept { return m_meshId; }
    bool isAlive() const { return m_meshManager.contains(m_meshId); }
    const CAllocatedMesh* resource() const { return m_meshManager.mesh(m_meshId); }

  private:
    EntityId m_meshId;
    CAllocatedMeshManager& m_meshManager;
  };
}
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

    EntityId registerMesh(const SMeshRawData&);

    bool contains(EntityId) const;
    const CAllocatedMesh* allocatedMesh(EntityId) const;

  private:
    nvrhi::DeviceHandle m_device;
    FUniquePtr<CMeshBufferAllocator> m_meshAllocator;
    FHashFlatMap<EntityId, FUniquePtr<CAllocatedMesh>> m_allocatedMeshes;
  };
  
}
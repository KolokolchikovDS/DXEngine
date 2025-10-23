module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import :AllocatedMesh;
import :MeshBufferAllocator;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityId;

namespace gfx
{
  export class CAllocatedMeshManager;

  
  export class CAllocatedMeshHandle
  {
  public:
    CAllocatedMeshHandle();

  private:
    CAllocatedMeshManager& m_meshManager;
    EntityId m_id;
  };



  
  class CAllocatedMeshManager
  {
  public:
    explicit CAllocatedMeshManager(nvrhi::IDevice*);

  private:
    nvrhi::DeviceHandle m_device;
    FUniquePtr<CMeshBufferAllocator> m_meshAllocator;
    FHashFlatMap<EntityId, FUniquePtr<CAllocatedMesh>> m_allocatedMeshes;
  };
}
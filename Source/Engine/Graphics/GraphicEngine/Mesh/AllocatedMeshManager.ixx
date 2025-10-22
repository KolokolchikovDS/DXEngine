module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import :AllocatedMesh;
import Engine.Graphics.GraphicsEngine.MeshBufferAllocator;
import Engine.Graphics.GraphicsEngine.PrimitiveMeshFactory;
import Engine.Foundation.CoreTypes;

namespace gfx
{
  export class CAllocatedMeshManager
  {
  public:
    explicit CAllocatedMeshManager(nvrhi::IDevice*);

    const CAllocatedMesh* getMesh(const FString& name) const;

    [[nodiscard]] bool createMesh(EPrimitiveType, const SBaseCreationData*, const FString& name);

  private:
    void createBaseGeometryMeshes();
    
    nvrhi::DeviceHandle m_device;
    FUniquePtr<CMeshBufferAllocator> m_meshAllocator;
    FHashFlatMap<FString, FUniquePtr<CAllocatedMesh>> m_allocatedMeshes;
  };
}
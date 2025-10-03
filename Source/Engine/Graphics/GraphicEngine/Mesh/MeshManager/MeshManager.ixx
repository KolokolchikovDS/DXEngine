module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.MeshManager;
import Engine.Graphics.GraphicsEngine.Mesh;
import Engine.Graphics.GraphicsEngine.MeshBufferAllocator;
import Engine.Graphics.GraphicsEngine.PrimitiveMeshFactory;
import Engine.Foundation.CoreTypes;

namespace gfx
{
  export enum class EPrimitiveType : uint8
  {
    Box,
    Sphere,
    Geosphere,
    Cylinder,
    Grid
  };
  
  export class CMeshManager
  {
  public:
    explicit CMeshManager(nvrhi::IDevice*);

    const CMesh* getMesh(const FString& name) const;

    [[nodiscard]] bool createMesh(EPrimitiveType, const SBaseCreationData*, const FString& name);

  private:
    void createBaseGeometryMeshes();
    
    nvrhi::DeviceHandle m_device;
    FUniquePtr<CMeshBufferAllocator> m_meshAllocator;
    FHashFlatMap<FString, FUniquePtr<CMesh>> m_meshes;
  };
}
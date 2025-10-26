export module Engine.Runtime.Assets.MeshManager;
import :Mesh;
import :PrimitiveMeshFactory;
import Engine.Graphics.GraphicsEngine.ResourceManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityId;

namespace asset
{
  export class CMeshManager
  {
  public:
    explicit CMeshManager(gfx::CResourceManager&);

    

  private:
    void createBuiltInPrimitives();

    FHashFlatMap<EntityId, FUniquePtr<CMesh>> m_meshes;
    FHashFlatMap<EPrimitiveType, EntityId> m_builtInPrimitiveIds{};
    CPrimitiveMeshFactory m_primitiveFactory;
  };
}
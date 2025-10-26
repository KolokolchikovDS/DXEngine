export module Engine.Runtime.Assets.MeshManager;
import :Mesh;
import :PrimitiveMeshFactory;
import :PrimitiveCreationData;
import Engine.Graphics.GraphicsEngine.ResourceManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityId;
import Engine.Foundation.Entity;
import Engine.Foundation.IResourceHandle;
import Engine.Foundation.AssetTypes;

namespace asset
{
  export class CMeshManager;
  export class CMeshHandle;

  class CMeshManager
  {
  public:
    explicit CMeshManager(gfx::CResourceManager&);

    std::optional<CMeshHandle> createMesh(SMeshRawData, FString);

    std::optional<CMeshHandle> createPrimitiveBoxMesh(const SBoxCreatingData&, const FString&);
    std::optional<CMeshHandle> createPrimitiveSphereMesh(const SSphereCreatingData&, const FString&);
    std::optional<CMeshHandle> createPrimitiveGeosphereMesh( const SGeosphereCreatingData&, const FString&);
    std::optional<CMeshHandle> createPrimitiveCylinderMesh(const SCylinderCreatingData&, const FString&);
    std::optional<CMeshHandle> createPrimitiveGridMesh(const SGridCreatingData&, const FString&);
    
    bool contains(EntityId) const;
    
    const CMesh* mesh(EntityId) const;
    std::optional<CMeshHandle> meshHandle(EntityId) const;
    
    const CMesh* builtInPrimitiveMesh(EPrimitiveType) const;
    std::optional<CMeshHandle>  builtInPrimitiveMeshHandle(EPrimitiveType) const;
  
  private:
    void createBuiltInPrimitives();
    const CMesh* findBuiltInPrimitiveMesh(EPrimitiveType) const;
    void emplaceBuiltInPrimitive(FUniquePtr<CMesh>, EPrimitiveType);
    std::optional<CMeshHandle> emplaceNewPrimitive(FUniquePtr<CMesh>);

    FHashFlatMap<EntityId, FUniquePtr<CMesh>> m_meshes;
    FHashFlatMap<EPrimitiveType, EntityId> m_builtInPrimitiveIds{};
    CPrimitiveMeshFactory m_primitiveMeshFactory;
  };


  class CMeshHandle final : public core::IResourceHandle
  {
  public:
    explicit CMeshHandle(EntityId, const CMeshManager&);
    EntityId id() const override;
    bool exist() const override;
    const core::CEntity* resource() const override;
    core::EResourceType type() const override;
    void clear() override;

  private:
    EntityId m_id;
    const CMeshManager& m_meshManager;
  };
  
}
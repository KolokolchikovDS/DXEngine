export module Engine.Runtime.Assets.MeshManager;
import :Mesh;
import :PrimitiveMeshFactory;
import :PrimitiveCreationData;
import Engine.Graphics.GraphicsEngine.ResourceManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;
import Engine.Foundation.AssetTypes;
import <optional>;

namespace asset
{
  export class CMeshManager;
  export class CMeshHandle;

  class CMeshManager
  {
  public:
    explicit CMeshManager(gfx::CResourceManager&);

    CMeshHandle createPrimitiveBoxMesh(const SBoxCreatingData&, const FString&);
    CMeshHandle createPrimitiveSphereMesh(const SSphereCreatingData&, const FString&);
    CMeshHandle createPrimitiveGeosphereMesh(const SGeosphereCreatingData&, const FString&);
    CMeshHandle createPrimitiveCylinderMesh(const SCylinderCreatingData&, const FString&);
    CMeshHandle createPrimitiveGridMesh(const SGridCreatingData&, const FString&);

    bool contains(EntityId) const;

    const CMesh* mesh(EntityId) const;
    std::optional<CMeshHandle> meshHandle(EntityId) const;

    const CMesh* builtInPrimitiveMesh(EPrimitiveType) const;
    std::optional<CMeshHandle> builtInPrimitiveMeshHandle(EPrimitiveType) const;

  private:
    void createBuiltInPrimitives();
    const CMesh* findBuiltInPrimitiveMesh(EPrimitiveType) const;
    void emplaceBuiltInPrimitive(FUniquePtr<CMesh>, EPrimitiveType);
    CMeshHandle emplaceNewPrimitive(FUniquePtr<CMesh>);

    FHashFlatMap<EntityId, FUniquePtr<CMesh>> m_meshes;
    FHashFlatMap<EPrimitiveType, EntityId> m_builtInPrimitiveIds{};
    CPrimitiveMeshFactory m_primitiveMeshFactory;
  };


  class CMeshHandle final : public core::IEntityHandle
  {
  public:
    explicit CMeshHandle(EntityId, const CMeshManager&);

    CMeshHandle(const CMeshHandle&)            = delete;
    CMeshHandle& operator=(const CMeshHandle&) = delete;
    CMeshHandle(CMeshHandle&&)                 = default;

    CMeshHandle& operator=(CMeshHandle&& rhs) noexcept
    {
      m_id = rhs.m_id;
      m_meshManager = rhs.m_meshManager;
      return *this;
    }

    // IResourceHandle
    EntityId id() const override;
    bool exist() const override;
    const core::CEntity* entity() const override;
    core::EEntityType type() const override;

    // own
    const CMesh& mesh() const;

  private:
    EntityId m_id;
    const CMeshManager* m_meshManager;
  };
}
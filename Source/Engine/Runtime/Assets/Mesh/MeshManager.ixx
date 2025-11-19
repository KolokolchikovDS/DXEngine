export module Engine.Runtime.Assets.MeshManager;
export import :Mesh;
export import :PrimitiveMeshFactory;
export import :PrimitiveCreationData;
import Engine.Graphics.GraphicsEngine.ResourceManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.AssetId;
import Engine.Foundation.RenderTypes;
import <optional>;

namespace asset
{
  export class CMeshManager
  {
  public:
    explicit CMeshManager(gfx::CResourceManager&);

    core::CAssetId createPrimitiveBoxMesh(const SBoxCreatingData&, const FString&);
    core::CAssetId createPrimitiveSphereMesh(const SSphereCreatingData&, const FString&);
    core::CAssetId createPrimitiveGeosphereMesh(const SGeosphereCreatingData&, const FString&);
    core::CAssetId createPrimitiveCylinderMesh(const SCylinderCreatingData&, const FString&);
    core::CAssetId createPrimitiveGridMesh(const SGridCreatingData&, const FString&);

    bool contains(core::CAssetId) const;

    const CMeshAsset* mesh(core::CAssetId) const;

    const CMeshAsset* builtInPrimitiveMesh(EPrimitiveType) const;
    core::CAssetId builtInPrimitiveMeshHandle(EPrimitiveType) const;

  private:
    void createBuiltInPrimitives();
    const CMeshAsset* findBuiltInPrimitiveMesh(EPrimitiveType) const;
    void emplaceBuiltInPrimitive(FUniquePtr<CMeshAsset>, EPrimitiveType);
    core::CAssetId emplaceNewPrimitive(FUniquePtr<CMeshAsset>);

    FHashFlatMap<core::IdType, FUniquePtr<CMeshAsset>> m_meshes;
    FHashFlatMap<EPrimitiveType, core::IdType> m_builtInPrimitiveIds{};
    CPrimitiveMeshFactory m_primitiveMeshFactory;
  };
}
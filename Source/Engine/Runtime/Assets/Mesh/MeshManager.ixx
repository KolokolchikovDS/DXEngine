export module Engine.Runtime.Assets.MeshManager;
export import :Mesh;
export import :MeshFactory;
export import :PrimitiveCreationData;

import Engine.Graphics.RenderResourceManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.AssetId;
import Engine.Foundation.RenderTypes;


namespace asset
{
  export class CMeshManager
  {
  public:
    explicit CMeshManager(gfx::CRenderResourceManager&);
    
    bool contains(core::CAssetId) const;
    const CMeshAsset* mesh(FStringView name) const;

  private:
    void loadMesh(FStringView);
    core::CAssetId emplaceNewPrimitive(FUniquePtr<CMeshAsset>);

    gfx::CRenderResourceManager& m_gfxResourceManager;
    FHashFlatMap<core::CAssetId, FUniquePtr<CMeshAsset>> m_primitiveMeshes;
    FHashFlatMap<FString, FUniquePtr<CMeshAsset>> m_meshes;
    CMeshFactory m_meshFactory;
  };
}
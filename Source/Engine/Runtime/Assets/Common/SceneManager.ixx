export module Engine.Runtime.Assets.SceneManager;
export import Engine.Runtime.Assets.MeshAsset;
import Engine.Runtime.Assets.SceneLoader;
import Engine.Runtime.Assets.PrimitiveCreationData;

import Engine.Graphics.RenderResourceManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.AssetId;
import Engine.Foundation.RenderTypes;


namespace asset
{
  export class CSceneManager
  {
  public:
    explicit CSceneManager(gfx::CRenderResourceManager&);
    
    bool contains(core::CAssetId) const;
    const CMeshAsset* mesh(FStringView name) const;

  private:
    void loadMesh(FStringView);
    core::CAssetId emplaceNewPrimitive(FUniquePtr<CMeshAsset>);

    gfx::CRenderResourceManager& m_gfxResourceManager;
    FHashFlatMap<core::CAssetId, FUniquePtr<CMeshAsset>> m_primitiveMeshes;
    FHashFlatMap<FString, FUniquePtr<CMeshAsset>> m_meshes;
    FHashFlatMap<FString, FUniquePtr<CSceneAsset>> m_scenes;
    
    CSceneLoader m_sceneLoader;
  };
}
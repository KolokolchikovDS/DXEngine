export module Engine.Runtime.Assets.Manager;

export import Engine.Runtime.Assets.SceneManager;
export import Engine.Foundation.TextTypes;
export import Engine.Foundation.RenderTypes;
import Engine.Runtime.Assets.Font.Manager;


import Engine.Graphics.RenderResourceManager;


import Engine.Foundation.CoreTypes;

namespace asset
{
  export const FString c_defaultFont = "PTN77F";
  
  
  export class CAssetManager
  {
  public:
    explicit CAssetManager(gfx::CRenderResourceManager&);
    
    const CMeshAsset*  loadMesh(FStringView name);
    const core::LoadedScene* loadScene(FStringView name);

    const CMeshAsset*  mesh(FStringView name) const;
    const core::LoadedScene* scene(FStringView name) const;
    
    void loadFont(const FString& fontName);
    const core::FontData& fontData(const FString& fontName) const;
  
  private:
    CSceneManager m_sceneManager;
    CFontManager m_fontManager;
    
    FHashFlatMap<FString, FUniquePtr<CMeshAsset>> m_meshes;
    FHashFlatMap<FString, FUniquePtr<CMeshAsset>> m_materials;
    FHashFlatMap<FString, FUniquePtr<core::LoadedScene>> m_scenes;
  };
}
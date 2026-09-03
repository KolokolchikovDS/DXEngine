export module Engine.Runtime.Assets.Manager;

export import Engine.Runtime.Assets.SceneManager;
export import Engine.Foundation.TextTypes;
export import Engine.Foundation.RenderTypes;
import Engine.Runtime.Assets.Font.Manager;


import Engine.Graphics.RenderResourceManager;


import Engine.Foundation.CoreTypes;

namespace asset
{
  export class CAssetManager
  {
  public:
    explicit CAssetManager(gfx::CRenderResourceManager&);
    
    const CMeshAsset*  loadMesh(FStringView name);
    const core::LoadedScene* loadScene(FStringView name);

    const CMeshAsset*  mesh(FStringView name) const;
    const core::LoadedScene* scene(FStringView name) const;
    
    void loadFont(const FString& fontName);
    void loadAllFonts();
    const core::FontData& fontData(const FString& fontName) const;
    const CFontManager& fontManager() const noexcept { return m_fontManager; }
  
private:
    CSceneManager m_sceneManager;
    CFontManager m_fontManager;
  };
}
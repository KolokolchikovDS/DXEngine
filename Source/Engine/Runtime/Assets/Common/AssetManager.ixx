export module Engine.Runtime.Assets.Manager;

export import Engine.Runtime.Assets.SceneManager;
export import Engine.Foundation.TextTypes;
import Engine.Runtime.Assets.Font.Manager;

import Engine.Graphics.RenderResourceManager;


import Engine.Foundation.CoreTypes;

namespace asset
{
  export const FString c_defaultFont = "PTN77F";
  
  
  export class CAssetManager
  {
  public:
    explicit CAssetManager(gfx::CRenderResourceManager& resourceManager)
      : m_sceneManager{resourceManager},
        m_fontManager{resourceManager}
    {
      loadFont(c_defaultFont);
    }
    
    
    const CMeshAsset*  loadMesh(FStringView name);
    const CSceneAsset* loadScene(FStringView name);

    const CMeshAsset*  mesh(FStringView name) const;
    const CSceneAsset* scene(FStringView name) const;
    
    void loadFont(const FString& fontName)
    {
      m_fontManager.loadFont(fontName);
    }
    
    const core::FontData& fontData(const FString& fontName) const
    {
      return m_fontManager.fontData(fontName);
    }

  private:
    CSceneManager m_sceneManager;
    CFontManager m_fontManager;
  };
}
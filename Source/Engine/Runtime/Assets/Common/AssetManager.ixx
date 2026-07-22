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
    explicit CAssetManager(gfx::CRenderResourceManager&);
    
    
    const CMeshAsset*  loadMesh(FStringView);
    const CSceneAsset* loadScene(FStringView name);

    const CMeshAsset*  mesh(FStringView name) const;
    const CSceneAsset* scene(FStringView name) const;
    
    void loadFont(const FString& fontName);
    const core::FontData& fontData(const FString& fontName) const;
  
  private:
    CSceneManager m_sceneManager;
    CFontManager m_fontManager;
  };
}
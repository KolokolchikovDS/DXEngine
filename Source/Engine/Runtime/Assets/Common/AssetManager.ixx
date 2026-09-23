export module Engine.Runtime.Assets.Manager;

export import Engine.Runtime.Assets.SceneManager;
export import Engine.Foundation.TextTypes;
export import Engine.Foundation.RenderTypes;
import Engine.Runtime.Assets.Font.Manager;


import Engine.Graphics.RenderResourceManager;


import Engine.Foundation.CoreTypes;
import Engine.Foundation.IdsExport;

namespace asset
{
  export class CAssetManager
  {
  public:
    explicit CAssetManager(gfx::CRenderResourceManager&);
    
    const CMeshAsset*  loadMesh(FStringView name);
    const core::LoadedScene* loadScene(FStringView name);

    // Non blocking load: the CPU half runs on a worker, pollLoad* publishes it on the render thread and
    // returns the asset exactly once.
    void beginLoadScene(FStringView name);
    void beginLoadMesh(FStringView name);
    const core::LoadedScene* pollLoadScene();
    const CMeshAsset* pollLoadMesh();
    void cancelLoad();
    bool loadInProgress() const;
    SLoadProgress loadProgress() const;

    const CMeshAsset*  mesh(FStringView name) const;
    const core::LoadedScene* scene(FStringView name) const;
    FVector<FString> availableScenes() const;

    // Наличие закешированного контейнера и сводка по кэшу (для меню сцен и лога).
    bool isCachedScene(FStringView name) const;
    FString cacheSummary() const;

    
    void loadFont(const FString& fontName);
    void loadAllFonts();
    const core::FontData& fontData(const FString& fontName) const;
    const CFontManager& fontManager() const noexcept { return m_fontManager; }
  
private:
    CSceneManager m_sceneManager;
    CFontManager m_fontManager;
  };
}
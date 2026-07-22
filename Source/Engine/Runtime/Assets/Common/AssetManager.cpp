module Engine.Runtime.Assets.Manager;

asset::CAssetManager::CAssetManager(gfx::CRenderResourceManager& resourceManager)
  : m_sceneManager{resourceManager},
    m_fontManager{resourceManager}
{
  loadFont(c_defaultFont);
}

void asset::CAssetManager::loadFont(const FString& fontName)
{
  m_fontManager.loadFont(fontName);
}

const core::FontData& asset::CAssetManager::fontData(const FString& fontName) const
{
  return m_fontManager.fontData(fontName);
}
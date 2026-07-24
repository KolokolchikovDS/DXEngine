module Engine.Runtime.Assets.Manager;

asset::CAssetManager::CAssetManager(gfx::CRenderResourceManager& resourceManager)
  : m_sceneManager{resourceManager},
    m_fontManager{resourceManager}
{
  loadFont(c_defaultFont);
}

const asset::CMeshAsset* asset::CAssetManager::loadMesh(FStringView name)
{
}

const core::LoadedScene* asset::CAssetManager::loadScene(FStringView name)
{
}

const asset::CMeshAsset* asset::CAssetManager::mesh(FStringView name) const
{
}

const core::LoadedScene* asset::CAssetManager::scene(FStringView name) const
{
}

void asset::CAssetManager::loadFont(const FString& fontName)
{
  m_fontManager.loadFont(fontName);
}

const core::FontData& asset::CAssetManager::fontData(const FString& fontName) const
{
  return m_fontManager.fontData(fontName);
}
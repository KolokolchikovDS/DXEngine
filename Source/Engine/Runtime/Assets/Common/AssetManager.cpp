module Engine.Runtime.Assets.Manager;

import Engine.Runtime.Assets.Font.Builder;

asset::CAssetManager::CAssetManager(gfx::CRenderResourceManager& resourceManager)
  : m_sceneManager{resourceManager},
    m_fontManager{resourceManager}
{
  loadFont(asset::c_defaultFont);
  loadAllFonts();
}

const asset::CMeshAsset* asset::CAssetManager::loadMesh(FStringView name)
{
  return m_sceneManager.loadMesh(name);
}

const core::LoadedScene* asset::CAssetManager::loadScene(FStringView name)
{
  return m_sceneManager.loadScene(name);
}

void asset::CAssetManager::beginLoadScene(FStringView name)
{
  m_sceneManager.beginLoadScene(name);
}

void asset::CAssetManager::beginLoadMesh(FStringView name)
{
  m_sceneManager.beginLoadMesh(name);
}

const core::LoadedScene* asset::CAssetManager::pollLoadScene()
{
  return m_sceneManager.pollLoadScene();
}

const asset::CMeshAsset* asset::CAssetManager::pollLoadMesh()
{
  return m_sceneManager.pollLoadMesh();
}

void asset::CAssetManager::cancelLoad()
{
  m_sceneManager.cancelLoad();
}

bool asset::CAssetManager::loadInProgress() const
{
  return m_sceneManager.loadInProgress();
}

asset::SLoadProgress asset::CAssetManager::loadProgress() const
{
  return m_sceneManager.loadProgress();
}

const asset::CMeshAsset* asset::CAssetManager::mesh(FStringView name) const
{
  return m_sceneManager.mesh(name);
}

const core::LoadedScene* asset::CAssetManager::scene(FStringView name) const
{
  return m_sceneManager.scene(name);
}

FVector<FString> asset::CAssetManager::availableScenes() const
{
  return m_sceneManager.availableScenes();
}

bool asset::CAssetManager::isCachedScene(FStringView name) const
{
  return m_sceneManager.isCachedScene(name);
}

FString asset::CAssetManager::cacheSummary() const
{
  return m_sceneManager.cacheSummary();
}

void asset::CAssetManager::loadFont(const FString& fontName)
{
  m_fontManager.loadFont(fontName);
}

void asset::CAssetManager::loadAllFonts()
{
  for (const auto& fontName : asset::getFontFileNames())
    if (!m_fontManager.containsFont(fontName))
      m_fontManager.loadFont(fontName);
}

const core::FontData& asset::CAssetManager::fontData(const FString& fontName) const
{
  return m_fontManager.fontData(fontName);
}
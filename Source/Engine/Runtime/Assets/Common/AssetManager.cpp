module Engine.Runtime.Assets.Manager;
import Engine.Foundation.CoreTypes;
import Engine.Graphics.GraphicsEngine.ResourceManager;

asset::CAssetManager::CAssetManager(gfx::CResourceManager& resourceManager)
{
  m_meshManager = makeUniquePtr<CMeshManager>(resourceManager);
}

asset::CMeshManager& asset::CAssetManager::meshManager()
{
  return *m_meshManager;
}

const asset::CMeshManager& asset::CAssetManager::meshManager() const
{
  return *m_meshManager;
}
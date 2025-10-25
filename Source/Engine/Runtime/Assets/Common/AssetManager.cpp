module Engine.Runtime.Assets.Manager;
import Engine.Foundation.CoreTypes;
import Engine.Graphics.GraphicsEngine.ResourceManager;

asset::CAssetManager::CAssetManager(gfx::CResourceManager& resourceManager)
{
  m_primitiveMeshManager = makeUniquePtr<CPrimitiveMeshManager>(resourceManager.meshManager());
}

asset::CPrimitiveMeshManager& asset::CAssetManager::primitiveMeshManager() noexcept
{
  return *m_primitiveMeshManager;
}

const asset::CPrimitiveMeshManager& asset::CAssetManager::primitiveMeshManager() const noexcept
{
  return *m_primitiveMeshManager;
}
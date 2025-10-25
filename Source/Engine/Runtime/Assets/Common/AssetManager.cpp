module Engine.Runtime.Assets.Manager;
import Engine.Foundation.CoreTypes;

asset::CAssetManager::CAssetManager(gfx::CResourceManager& resourceManager)
{
  m_primitiveMeshManager = makeUniquePtr<CPrimitiveMeshManager>(resourceManager);
}

void asset::CAssetManager::createBuiltInPrimitives()
{
  
}
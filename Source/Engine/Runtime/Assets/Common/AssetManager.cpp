module Engine.Runtime.Assets.Manager;
import Engine.Foundation.CoreTypes;
import Engine.Graphics.GraphicsEngine.ResourceManager;

asset::CAssetManager::CAssetManager(gfx::CResourceManager& resourceManager)
{
  m_meshManager = makeUniquePtr<CMeshManager>(resourceManager.allocatedMeshManager());
}


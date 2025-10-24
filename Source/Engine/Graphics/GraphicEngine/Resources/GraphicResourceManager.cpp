module Engine.Graphics.GraphicsEngine.ResourceManager;
import Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Foundation.CoreTypes;


gfx::CResourceManager::CResourceManager(nvrhi::IDevice* device)
{
  m_meshManager = makeUniquePtr<CAllocatedMeshManager>(device);
}

std::optional<gfx::CAllocatedMeshHandle> gfx::CResourceManager::registerMesh(const SMeshRawData& data)
{
  return m_meshManager->registerMesh(data);
}
module Engine.Graphics.ResourceManager;
import Engine.Graphics.GpuGeometryManager;
import Engine.Foundation.CoreTypes;


gfx::CResourceManager::CResourceManager(nvrhi::IDevice* device)
{
  m_meshManager = makeUniquePtr<CGpuGeometryManager>(device);
}
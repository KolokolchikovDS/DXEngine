module Engine.Graphics.GpuBuffersManager;
import Engine.Foundation.CoreTypes;


gfx::CGpuBuffersManager::CGpuBuffersManager(nvrhi::IDevice* device)
{
  m_geometryManager = makeUniquePtr<CGeometryManager>(device);
}
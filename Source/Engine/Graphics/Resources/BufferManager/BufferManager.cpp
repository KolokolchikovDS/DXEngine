module Engine.Graphics.BufferManager;
import Engine.Graphics.GpuGeometryManager;
import Engine.Foundation.CoreTypes;


gfx::CBufferManager::CBufferManager(nvrhi::IDevice* device)
{
  m_geometryManager = makeUniquePtr<CGeometryManager>(device);
}
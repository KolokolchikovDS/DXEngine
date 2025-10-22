module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Foundation.CoreTypes;
import <memory>;


gfx::CAllocatedMeshManager::CAllocatedMeshManager(nvrhi::IDevice* pDevice)
  : m_device(pDevice)
{
  m_meshAllocator = makeUniquePtr<CMeshBufferAllocator>(m_device);
  createBaseGeometryMeshes();
}


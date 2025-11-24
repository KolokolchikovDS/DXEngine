module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GeometryManager;
export import :GpuMesh;
import :MeshBuffer;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;
import <optional>;


namespace gfx
{
  export struct SMeshBuffers
  {
    nvrhi::BufferHandle vertexBuffer;
    nvrhi::BufferHandle indexBuffer;
  };


  export class CGeometryManager
  {
  public:
    explicit CGeometryManager(nvrhi::IDevice* pDevice)
    : m_device(pDevice)
    {
      m_staticMeshBuffer = makeUniquePtr<CMeshBuffer>(m_device);
    }

    CGpuMesh registerStaticMesh(const core::SMeshRawData& data)
    {
      return  m_staticMeshBuffer->allocateMesh(data);
    }
    
    SMeshBuffers staticGeometryBuffers() const noexcept
    {
      return SMeshBuffers{.vertexBuffer = m_staticMeshBuffer->vertexBuffer(), .indexBuffer = m_staticMeshBuffer->indexBuffer()};
    }

  private:
    nvrhi::DeviceHandle m_device;
    FUniquePtr<CMeshBuffer> m_staticMeshBuffer;
  };
}
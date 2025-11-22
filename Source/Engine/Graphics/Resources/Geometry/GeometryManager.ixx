module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GeometryManager;
import :GpuMesh;
import :MeshBufferAllocator;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;
import <optional>;


namespace gfx
{
  export class CGeometryManager
  {
  public:
    explicit CGeometryManager(nvrhi::IDevice*);

    core::CGpuMeshId registerMesh(const SMeshRawData&);

    bool contains(core::CGpuMeshId) const;
    const CGpuMesh* allocatedMesh(core::CGpuMeshId) const;

  private:
    nvrhi::DeviceHandle m_device;
    FUniquePtr<CMeshBufferAllocator> m_meshAllocator;
    FHashFlatMap<core::CGpuMeshId , FUniquePtr<CGpuMesh>> m_allocatedMeshes;
  };
}
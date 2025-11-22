module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GeometryManager;
import :GpuMesh;
import :MeshBufferAllocator;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.MeshId;
import <optional>;


namespace gfx
{
  export class CGeometryManager
  {
  public:
    explicit CGeometryManager(nvrhi::IDevice*);

    core::CMeshId registerMesh(const SMeshRawData&);

    bool contains(core::CMeshId) const;
    const CGpuMesh* allocatedMesh(core::CMeshId) const;

  private:
    nvrhi::DeviceHandle m_device;
    FUniquePtr<CMeshBufferAllocator> m_meshAllocator;
    FHashFlatMap<core::CMeshId , FUniquePtr<CGpuMesh>> m_allocatedMeshes;
  };
}
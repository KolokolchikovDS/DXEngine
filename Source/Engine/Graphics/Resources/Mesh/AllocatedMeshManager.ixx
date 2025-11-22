module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GpuGeometryManager;
import :GpuMesh;
import :MeshBufferAllocator;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.MeshId;

import <optional>;

namespace gfx
{
  export class CGpuGeometryManager
  {
  public:
    explicit CGpuGeometryManager(nvrhi::IDevice*);

    core::CMeshId registerMesh(const SMeshRawData&);

    bool contains(core::CMeshId) const;
    const CGpuMesh* allocatedMesh(core::CMeshId) const;

  private:
    nvrhi::DeviceHandle m_device;
    FUniquePtr<CMeshBufferAllocator> m_meshAllocator;
    FHashFlatMap<core::IdType, FUniquePtr<CGpuMesh>> m_allocatedMeshes;
  };
}
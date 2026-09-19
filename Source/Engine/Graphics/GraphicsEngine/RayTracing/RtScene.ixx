module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RtScene;

import Engine.Foundation.CoreTypes;

namespace gfx
{
  // Owns the acceleration structures the ray tracing passes trace against, and the geometry buffers
  // they are built from.
  //
  // The geometry it builds right now is the debug set of the ray tracing foundation: a ground plane
  // and a few boxes, enough to see the whole path working on its own - geometry buffers, the
  // bottom and the top level build, and inline ray queries in a compute shader - before the scene
  // meshes join in. Replacing that set with the uploaded mesh geometry is what turns this class
  // into the acceleration structure of the scene.
  export class CRtScene
  {
  public:
    CRtScene() = default;

    // Creates the geometry buffers and builds both levels of the hierarchy. The device has to
    // support ray queries - that is what the caller checks before calling in.
    void create(nvrhi::DeviceHandle device);

    nvrhi::rt::AccelStructHandle tlas() const noexcept { return m_tlas; }
    bool valid() const noexcept { return m_tlas != nullptr; }

    uint32 instanceCount() const noexcept { return m_instanceCount; }
    uint32 triangleCount() const noexcept { return m_triangleCount; }

  private:
    void buildDebugGeometry(nvrhi::IDevice* device);

    nvrhi::BufferHandle m_vertexBuffer;
    nvrhi::BufferHandle m_indexBuffer;
    nvrhi::rt::AccelStructHandle m_blas;
    nvrhi::rt::AccelStructHandle m_tlas;
    uint32 m_instanceCount = 0;
    uint32 m_triangleCount = 0;
  };
}

module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.RtScene;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Graphics.RenderResourceManager;

namespace gfx
{
  // Owns the acceleration structure the ray tracing passes trace against, and rebuilds it from the
  // instances the frame submits.
  //
  // The bottom level structures belong to the meshes they were built from (the asset allocator owns
  // them); this class holds the top level structure and the per instance descriptors - which mesh,
  // where, and which material - that the ray tracing shaders read back from a hit.
  export class CRtScene
  {
  public:
    // Creates the top level structure with room for instanceCount instances if it does not have that
    // room yet. Returns true when a structure was created, which is when the caller has to hand the
    // new handle to the passes that bound the previous one.
    bool ensureCapacity(nvrhi::DeviceHandle device, size_t instanceCount);

    // Rebuilds the top level structure for this frame: one instance per render batch entry, with the
    // bottom level structure of that batch's mesh and the transform the instance carries. Returns true
    // when the structure was built, which is when the caller has to serialize against the frame's own
    // work: builds that overlapped it took the device down on this hardware.
    [[nodiscard]] bool update(nvrhi::CommandListHandle cmdList, const core::RenderPayload& payload, const CRenderResourceManager& resources);

    nvrhi::rt::AccelStructHandle tlas() const noexcept { return m_tlas; }
    bool valid() const noexcept { return m_tlas != nullptr; }

    uint32 instanceCount() const noexcept { return m_instanceCount; }
    size_t capacity() const noexcept { return m_capacity; }

  private:
    nvrhi::rt::AccelStructHandle m_tlas;
    FVector<nvrhi::rt::InstanceDesc> m_instances;
    FVector<nvrhi::rt::InstanceDesc> m_previousInstances;
    // What the ray tracing shaders read back from a hit, indexed by the instance id (the batch index):
    // the material and the geometry offsets of that instance (see GpuRtInstanceData).
    FVector<GpuRtInstanceData> m_instanceData;
    size_t m_capacity = 0;
    uint32 m_instanceCount = 0;
    // How many of the instances the structure currently holds may a visibility ray pass through (see
    // the instance flags in update).
    uint32 m_nonOpaqueInstanceCount = 0;
    bool m_tlasInvalidated = false;
  };
}

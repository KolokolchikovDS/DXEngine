module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.GpuCountersReadback;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Constants;

namespace gfx
{
  export struct GpuCounters
  {
    uint32 visibleInstances  = 0; // instances passing instance-level culling this frame (drawn)
    uint32 drawnMeshlets     = 0; // render items written (opaque + transparent, early + late)
    uint32 drawnTriangles    = 0; // triangles of all drawn meshlets (early + late)
    uint32 totalMeshlets     = 0; // selected-LOD meshlet totals over every instance
    uint32 totalTriangles    = 0; // selected-LOD triangle totals over every instance
    uint32 occludedMeshlets  = 0; // meshlets rejected by the HZB occlusion test
    uint32 frustumCulledMeshlets  = 0; // meshlets rejected by the frustum tests (late pass)
    uint32 subpixelCulledMeshlets = 0; // meshlets rejected by the subpixel test (late pass)
    uint32 coneCulledMeshlets     = 0; // meshlets rejected by the cone test (late pass)
    uint32 coneTestedMeshlets     = 0; // meshlets that reached the cone test (late pass)
    uint32 coneCulledSmallMeshlets = 0; // cone-rejected meshlets below the small-pixel threshold
    uint32 coneCulledLargeMeshlets = 0; // cone-rejected meshlets at/above the threshold
    uint32 hzbTestedMeshlets      = 0; // meshlets tested against the HZB (late pass)
  };

  export class CGpuCountersReadback
  {
  public:
    explicit CGpuCountersReadback(nvrhi::DeviceHandle device);

    void beginFrame() noexcept { ++m_frameCount; }
    void pollCounters(bool gpuStatsEnabled);
    void copyCounters(nvrhi::CommandListHandle cmd, nvrhi::BufferHandle frameCounts, size_t frameIndex) const;

    const GpuCounters& gpuCounters() const { return m_gpuCounters; }
    bool gpuCountersValid() const { return m_gpuCountersValid; }

  private:
    nvrhi::DeviceHandle m_device;
    size_t m_frameCount = 0;
    FVector<nvrhi::BufferHandle> m_countersReadback;
    GpuCounters m_gpuCounters{};
    bool m_gpuCountersValid = false;
  };
}
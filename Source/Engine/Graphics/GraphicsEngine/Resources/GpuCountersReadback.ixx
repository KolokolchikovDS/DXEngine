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
    uint32 visibleInstances     = 0;
    uint32 meshletCandidates    = 0;
    uint32 visibleMeshlets      = 0;
    uint32 triangles            = 0;
    uint32 totalVisibleMeshlets = 0;
    uint32 occludedMeshlets     = 0;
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
module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <cstring>
module Engine.Graphics.GpuCountersReadback;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Constants;


gfx::CGpuCountersReadback::CGpuCountersReadback(nvrhi::DeviceHandle device)
  : m_device{device}
{
  nvrhi::BufferDesc readbackDesc;
  readbackDesc.byteSize  = FRAME_COUNTERS_BUFFER_SIZE;
  readbackDesc.debugName = "FrameCountersReadback";
  readbackDesc.cpuAccess = nvrhi::CpuAccessMode::Read;
  readbackDesc.enableAutomaticStateTracking(nvrhi::ResourceStates::CopyDest);
  for (size_t idx = 0; idx < core::c_numFlyFrames; ++idx)
    m_countersReadback.push_back(m_device->createBuffer(readbackDesc));
}

void gfx::CGpuCountersReadback::pollCounters(bool gpuStatsEnabled)
{
  if (!gpuStatsEnabled || m_frameCount <= core::c_numFlyFrames)
    return;

  const auto readIdx = m_frameCount % core::c_numFlyFrames;
  auto* pData = m_device->mapBuffer(m_countersReadback[readIdx], nvrhi::CpuAccessMode::Read);
  if (pData)
  {
    const auto* words = static_cast<const uint32*>(pData);
    // VISIBLE_INSTANCES accumulates the early phase plus the appended late phase (see
    // ResetCounters); the late phase processes every instance, so its share is the frame total.
    m_gpuCounters.visibleInstances = words[VISIBLE_INSTANCES_COUNTER_OFFSET / 4] - words[EARLY_VISIBLE_INSTANCES_COUNTER_OFFSET / 4];
    m_gpuCounters.drawnMeshlets    = words[TOTAL_VISIBLE_MESHLETS_COUNTER_OFFSET / 4];
    m_gpuCounters.drawnTriangles   = words[TRIANGLES_COUNTER_OFFSET / 4];
    m_gpuCounters.totalMeshlets    = words[ALL_MESHLETS_COUNTER_OFFSET / 4];
    m_gpuCounters.totalTriangles   = words[ALL_TRIANGLES_COUNTER_OFFSET / 4];
    m_gpuCounters.occludedMeshlets = words[OCCLUDED_MESHLETS_COUNTER_OFFSET / 4];
    m_gpuCounters.frustumCulledMeshlets  = words[CULLED_FRUSTUM_MESHLETS_COUNTER_OFFSET / 4];
    m_gpuCounters.subpixelCulledMeshlets = words[CULLED_SUBPIXEL_MESHLETS_COUNTER_OFFSET / 4];
    m_gpuCounters.coneCulledMeshlets     = words[CULLED_CONE_MESHLETS_COUNTER_OFFSET / 4];
    m_gpuCounters.coneTestedMeshlets     = words[CONE_TESTED_MESHLETS_COUNTER_OFFSET / 4];
    m_gpuCounters.coneCulledSmallMeshlets = words[CONE_CULLED_SMALL_MESHLETS_COUNTER_OFFSET / 4];
    m_gpuCounters.coneCulledLargeMeshlets = words[CONE_CULLED_LARGE_MESHLETS_COUNTER_OFFSET / 4];
    m_gpuCounters.hzbTestedMeshlets      = words[HZB_TESTED_MESHLETS_COUNTER_OFFSET / 4];
    m_device->unmapBuffer(m_countersReadback[readIdx]);
    m_gpuCountersValid = true;
  }
}

void gfx::CGpuCountersReadback::copyCounters(nvrhi::CommandListHandle cmd, nvrhi::BufferHandle frameCounts, size_t frameIndex) const
{
  auto readback = m_countersReadback[frameIndex % core::c_numFlyFrames];
  cmd->copyBuffer(readback, 0, frameCounts, 0, FRAME_COUNTERS_BUFFER_SIZE);
}
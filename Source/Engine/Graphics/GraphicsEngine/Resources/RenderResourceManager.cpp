module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <Core/CheckMacros.h>
module Engine.Graphics.RenderResourceManager;

import Engine.Graphics.GpuAssetAllocator;
import Engine.Graphics.SceneUploader;
import Engine.Graphics.RHI.DX12.MemoryInfo;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdsExport;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;
import Engine.Foundation.Color;
import Engine.Foundation.CpuProfiler;

static_assert(sizeof(MeshletBounds) == 48, "MeshletBounds must stay 48 bytes to match the HLSL struct layout");


gfx::CRenderResourceManager::CRenderResourceManager(nvrhi::DeviceHandle pDevice, const dx12::CD3D12FrameManager& fm)
  : m_device{pDevice},
    m_bufferManager{m_device},
    m_textureManager{m_device, fm},
    m_samplers{m_device},
    m_assetAllocator{m_device, m_bufferManager},
    m_uploader{m_device, m_bufferManager, m_assetAllocator},
    m_countersReadback{m_device}
{
}

void gfx::CRenderResourceManager::updateResources(const core::RenderPayload& renderInfo, const nvrhi::FramebufferInfoEx& fbInfo)
{
  core::ProfileCpu pfCpu(__FUNCTION__, c_gfxColor);

  m_countersReadback.pollCounters(renderInfo.gpuStatsEnabled);
  m_uploader.updateResources(m_frameIndex, renderInfo, fbInfo);
}

nvrhi::BufferHandle gfx::CRenderResourceManager::bufferHandle(EBufferInstance resource) const
{
  return m_bufferManager.handle(resource, m_frameIndex);
}

nvrhi::TextureHandle gfx::CRenderResourceManager::textureHandle(ETextureInstance texture) const
{
  return m_textureManager.handle(texture, m_frameIndex);
}

nvrhi::TextureHandle gfx::CRenderResourceManager::textureHandlePrev(ETextureInstance texture) const
{
  // The frame managers slice their targets one per frame in flight: the previous frame's slice is the
  // one before the current index in the ring.
  const size_t previousFrame = (m_frameIndex + core::c_numFlyFrames - 1) % core::c_numFlyFrames;
  return m_textureManager.handle(texture, previousFrame);
}

nvrhi::SamplerHandle gfx::CRenderResourceManager::samplerHandle(ESamplerInstance sampler) const
{
  return m_samplers.handle(sampler);
}

dx12::GpuMemoryInfo gfx::CRenderResourceManager::gpuMemoryInfo() const
{
  return dx12::queryGpuMemoryInfo(m_device);
}
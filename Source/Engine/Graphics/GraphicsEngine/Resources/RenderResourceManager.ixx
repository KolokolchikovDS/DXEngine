module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <compare>
export module Engine.Graphics.RenderResourceManager;

import Engine.Graphics.Utils;
export import Engine.Graphics.BufferManager;
export import Engine.Graphics.TextureManager;
export import Engine.Graphics.AccelStructManager;
export import Engine.Graphics.Sampler;
import Engine.Graphics.Core.Types;
import Engine.Graphics.GpuAssetAllocator;
import Engine.Graphics.Rtxdi;
import Engine.Graphics.Ddgi;
import Engine.Graphics.SceneUploader;
export import Engine.Graphics.GpuCountersReadback;
import Engine.Graphics.RHI.DX12.MemoryInfo;
import Engine.Graphics.RHI.DX12.FrameManager;

import Engine.Foundation.InstanceId;
import Engine.Foundation.Constants;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdsExport;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;
import Engine.Foundation.Color;
import Engine.Foundation.CpuProfiler;


namespace gfx
{
  export class CRenderResourceManager
  {
  public:
    explicit CRenderResourceManager(nvrhi::DeviceHandle, const dx12::CD3D12FrameManager&);

    void beginFrame(size_t frameIndex) noexcept
    {
      m_frameIndex = frameIndex;
      m_countersReadback.beginFrame();

      // Promote the last frame's "current" temporal state to this frame's "previous"
      // so culling reads see the most recent result while writes target a separate buffer.
      m_bufferManager.swapTemporalVisibility();
    }
    void resizeWindowTextures()
    {
      m_textureManager.resizeWindowTextures();
      m_textureManager.resizeRenderTextures();
    }
    void updateResources(const core::RenderPayload&, const nvrhi::FramebufferInfoEx&);

    void setUpscalerState(Vec2 jitterOffset, bool enabled, Vec2 outputResolution)
    {
      m_uploader.setUpscalerState(jitterOffset, enabled, outputResolution);
    }


    Vec2 currentJitterOffset() const { return m_uploader.jitterOffset(); }
    const Matrix& prevRenderViewProj() const { return m_uploader.prevRenderViewProj(); }

    void allocateFont(core::GpuFontData font) { m_assetAllocator.allocateFont(std::move(font)); }
    core::CGpuMeshId allocateMesh(core::MeshletGeometry meshletGeo) { return m_assetAllocator.allocateMesh(std::move(meshletGeo)); }
    FVector<core::CGpuMeshId> allocateMeshes(FVector<core::MeshletGeometry>& geometries) { return m_assetAllocator.allocateMeshes(geometries); }
    core::CGpuTextureId allocateTexture(const core::DecodedTextureData& texture) { return m_assetAllocator.allocateTexture(texture); }
    int32 allocateMaterial(const GpuMaterialData& material) { return m_assetAllocator.allocateMaterial(material); }
    uint32 materialFlags(int32 materialIndex) const { return m_assetAllocator.materialFlags(materialIndex); }

    void beginAssetUpload() { m_assetAllocator.beginUpload(); }
    void flushAssetUpload() { m_assetAllocator.flushUpload(); }


    nvrhi::BufferHandle bufferHandle(EBufferInstance resource) const;
    nvrhi::TextureHandle textureHandle(ETextureInstance resource) const;

    // Where a mesh's ray tracing geometry sits in the shared buffers (see CGpuAssetAllocator::meshBlas).
    RtGeometryOffsets rtGeometryOffsets(core::CGpuMeshId id) const { return m_assetAllocator.meshRtOffsets(id); }
    nvrhi::IFramebuffer* sunShadowFramebuffer() const { return m_textureManager.sunShadowFramebuffer(); }
    nvrhi::IFramebuffer* localShadowFramebuffer() const { return m_textureManager.localShadowFramebuffer(); }

    // Rebuilds everything the RTXDI sampling pipeline owns for a freshly created sampling context:
    // its buffers and its PDF textures. Nothing here exists while the raster path is in charge.
    void refreshRtxdi(const CRtxdiManager& rtxdi)
    {
      m_bufferManager.refreshRtxdi(rtxdi);
      m_textureManager.refreshRtxdi(rtxdi);
    }

    // The DDGI volume's buffers and textures: sized from the manager once, they are what the probe
    // trace and the blending passes fill and what the shading samples.
    void refreshDdgi(const CDdgiManager& ddgi)
    {
      m_bufferManager.refreshDdgi(ddgi);
      m_textureManager.refreshDdgi(ddgi);
    }

    // The reflected specular of the ray traced path: half of the render size the frame draws at.
    void refreshRtReflection(uint32 renderWidth, uint32 renderHeight)
    {
      m_textureManager.refreshRtReflection(renderWidth, renderHeight);
    }

    // The traced occlusion of the ray traced path: half of the same size.
    void refreshRtAO(uint32 renderWidth, uint32 renderHeight)
    {
      m_textureManager.refreshRtAO(renderWidth, renderHeight);
    }
    const FVector<LocalShadowCaster>& localShadowCasters() const noexcept { return m_uploader.localShadowCasters(); }
    const FVector<GpuRtLightInfo>& rtxdiLights() const noexcept { return m_uploader.rtxdiLights(); }

    // The frame index the resource handles resolve to: the temporal passes address the same ring slot
    // the uploader of this frame wrote.
    [[nodiscard]] size_t frameIndex() const noexcept { return m_frameIndex; }

    // Writes CPU data into one frame copy of a buffer owned by the buffer manager: the passes that
    // fill their own inputs (the light buffer, the resampling constants) write through this. `count` is
    // a number of elements, matching the buffer's own update functions.
    void updateBuffer(nvrhi::CommandListHandle cmdList, EBufferInstance buffer, size_t frameIndex, const void* data, size_t count) const
    {
      m_bufferManager.updateData(cmdList, buffer, frameIndex, data, count);
    }

    nvrhi::TextureHandle textureHandlePrev(ETextureInstance texture) const;
    nvrhi::TextureHandle textureHandle(core::CGpuTextureId id) const { return m_assetAllocator.textureHandle(id); }
    nvrhi::SamplerHandle samplerHandle(ESamplerInstance) const;
    nvrhi::rt::AccelStructHandle accelStructHandle(EAccelStructInstance instance) const
    {
      return m_accelStructManager.handle(instance);
    }
    void setAccelStruct(EAccelStructInstance instance, nvrhi::rt::AccelStructHandle accelStruct)
    {
      m_accelStructManager.set(instance, std::move(accelStruct));
    }

    uint32 textureDescriptorIndex(core::CGpuTextureId id) const { return m_assetAllocator.textureDescriptorIndex(id); }
    nvrhi::BindingLayoutHandle bindlessTextureLayout() const { return m_assetAllocator.bindlessTextureLayout(); }
    nvrhi::DescriptorTableHandle bindlessTextureTable() const { return m_assetAllocator.bindlessTextureTable(); }

    const MeshRenderItem& meshletRenderItem(core::CGpuMeshId id) const { return m_assetAllocator.meshletRenderItem(id); }

    // Bottom level acceleration structure of an uploaded mesh; null when the device cannot trace
    // rays or the mesh carries no triangle list.
    nvrhi::rt::AccelStructHandle meshBlas(core::CGpuMeshId id) const { return m_assetAllocator.meshBlas(id); }

    // Builds the acceleration structures of the meshes whose ray tracing geometry arrived since the
    // last frame (see CGpuAssetAllocator::buildPendingMeshBlas); returns how many were built.
    size_t buildPendingMeshBlas(nvrhi::CommandListHandle cmdList, size_t budget)
    {
      return m_assetAllocator.buildPendingMeshBlas(cmdList, budget);
    }

    // Meshes that are still waiting for their bottom level structure.
    size_t pendingMeshBlas() const noexcept { return m_assetAllocator.pendingMeshBlas(); }

    size_t bufferMemoryBytes() const { return m_bufferManager.totalMemoryBytes(); }
    size_t transientBufferMemoryBytes() const { return m_bufferManager.transientMemoryBytes(); }
    size_t geometryBufferMemoryBytes() const { return m_bufferManager.geometryMemoryBytes(); }
    size_t renderTargetMemoryBytes() const { return m_textureManager.totalMemoryBytes(); }

    size_t textGroupCount() const noexcept { return m_uploader.textGroupCount(); }

    uint32 glyphletCount() const noexcept
    {
      return static_cast<uint32>(m_bufferManager.buffer(EBufferInstance::GlyphRenderItems).count());
    }

    size_t textureMemoryBytes() const { return m_assetAllocator.textureMemoryBytes(); }

    size_t meshCount() const { return m_assetAllocator.meshCount(); }
    size_t materialCount() const { return m_bufferManager.buffer(EBufferInstance::Materials).count(); }
    size_t textureCount() const { return m_assetAllocator.textureCount(); }

    dx12::GpuMemoryInfo gpuMemoryInfo() const;

    void copyCounters(nvrhi::CommandListHandle cmd, nvrhi::BufferHandle frameCounts, size_t frameIndex) const
    {
      m_countersReadback.copyCounters(cmd, frameCounts, frameIndex);
    }

    const GpuCounters& gpuCounters() const { return m_countersReadback.gpuCounters(); }
    bool gpuCountersValid() const { return m_countersReadback.gpuCountersValid(); }

  private:
    nvrhi::DeviceHandle m_device;
    size_t m_frameIndex = 0;

    CBufferManager m_bufferManager;
    CTextureManager m_textureManager;
    CAccelStructManager m_accelStructManager;
    CSamplerCache m_samplers;
    CGpuAssetAllocator m_assetAllocator;
    CSceneUploader m_uploader;
    CGpuCountersReadback m_countersReadback;
  };
}
module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.SceneUploader;

import Engine.Graphics.BufferManager;
import Engine.Graphics.GpuAssetAllocator;
import Engine.Graphics.RHI.DX12.GpuProfiler;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.TextTypes;
import Engine.Foundation.Math;
import Engine.Foundation.CpuProfiler;

namespace gfx
{
  export class CSceneUploader
  {
  public:
    CSceneUploader(nvrhi::DeviceHandle device, CBufferManager& bufferManager, const CGpuAssetAllocator& assetAllocator);

    void updateResources(size_t frameIndex, const core::RenderPayload& renderInfo, const nvrhi::FramebufferInfoEx& fbInfo);

    void setUpscalerState(Vec2 jitterOffset, bool enabled, Vec2 outputResolution) noexcept
    {
      m_jitterOffset     = jitterOffset;
      m_upscalerEnabled  = enabled;
      m_outputResolution = outputResolution;
    }


    Vec2 jitterOffset() const noexcept { return m_jitterOffset; }
    bool upscalerEnabled() const noexcept { return m_upscalerEnabled; }
    const Matrix& prevRenderViewProj() const noexcept { return m_prevRenderViewProj; }

    size_t textGroupCount() const noexcept { return m_textGroupMapLocal.size(); }

    // Last uploaded local shadow casters (tile layout for the atlas passes).
    const FVector<LocalShadowCaster>& localShadowCasters() const noexcept { return m_localShadowCasters; }

    // The RTXDI light buffer staging: the frame's lights in the polymorphic layout the resampling
    // shaders sample (spheres and cones), plus the sun, filled next to the frame data.
    const FVector<GpuRtLightInfo>& rtxdiLights() const noexcept { return m_rtxdiLights; }

  private:
    void buildTextGroupMap(const FVector<core::CharacterRenderPayload>& characters);
    void updateLocalInstancedBatches(const core::RenderPayload& renderInfo);
    void buildRtxdiLightData(const core::RenderPayload& renderInfo);

    nvrhi::DeviceHandle m_device;
    CBufferManager& m_bufferManager;
    const CGpuAssetAllocator& m_assetAllocator;

    FVector<InstancedBatch> m_instancedBatchesLocal;
    FVector<TextGroupMapping> m_textGroupMapLocal;
    FVector<LocalShadowCaster> m_localShadowCasters;
    FVector<GpuRtLightInfo> m_rtxdiLights;
    uint32 m_maxVisibleMeshlets = 0;
    Matrix m_prevRenderViewProj; // identity until the second rendered frame
    Vec2 m_jitterOffset;
    bool m_upscalerEnabled  = false;
    Vec2 m_outputResolution;
    FVector<nvrhi::CommandListHandle> m_commandLists;
  };
}
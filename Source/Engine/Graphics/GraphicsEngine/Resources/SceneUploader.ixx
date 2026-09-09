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

    size_t textGroupCount() const noexcept { return m_textGroupMapLocal.size(); }

  private:
    void buildTextGroupMap(const FVector<core::CharacterRenderPayload>& characters);
    void updateLocalInstancedBatches(const core::RenderPayload& renderInfo);

    nvrhi::DeviceHandle m_device;
    CBufferManager& m_bufferManager;
    const CGpuAssetAllocator& m_assetAllocator;

    FVector<InstancedBatch> m_instancedBatchesLocal;
    FVector<TextGroupMapping> m_textGroupMapLocal;
    uint32 m_maxVisibleMeshlets = 0;
    Matrix m_prevRenderViewProj; // identity until the second rendered frame
    FVector<nvrhi::CommandListHandle> m_commandLists;
  };
}
module;
#include <nvrhi/nvrhi.h>
#include <d3d12.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.RenderResourceManager;

import Engine.Graphics.MeshletResources;
import Engine.Graphics.Utils;
import Engine.Graphics.DynamicBuffer;
import Engine.Graphics.ConstantBuffer;
import Engine.Graphics.Core.Types;
import Engine.Graphics.Core.GpuProfiler;
import Engine.Graphics.TextResources;

import Engine.Foundation.InstanceId;
import Engine.Foundation.Constants;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;
import Engine.Foundation.Color;
import Engine.Foundation.CpuProfiler;


namespace gfx
{
  constexpr size_t c_initialDebugLinesCapacity = 1024;
  constexpr size_t c_initialInstanceCapacity   = 1000 * 1024;


  export class CRenderResourceManager
  {
    using DebugPrimitivesBuffer         = CDynamicBuffer<DebugLineRenderItem, core::c_numFlyFrames>;
    using InstanceBuffer                = CDynamicBuffer<InstanceData, core::c_numFlyFrames>;
    using InstancedBatchesPayloadBuffer = CDynamicBuffer<InstancedBatchPayload, core::c_numFlyFrames>;
    using FrameDataBuffer               = CConstantBuffer<FrameData, core::c_numFlyFrames>;

  public:
    explicit CRenderResourceManager(nvrhi::IDevice*);

    void beginFrame(size_t frameIndex) noexcept { m_frameIndex = frameIndex; }
    void updateResources(const core::SceneRenderInfo&, const nvrhi::FramebufferInfoEx&);
    
    TextResources& textResources() noexcept { return m_textResources; }
    const TextResources& textResources() const noexcept { return m_textResources; }

    CMeshletResources& meshletResources() noexcept { return m_meshletBuffer; }
    const CMeshletResources& meshletResources() const noexcept { return m_meshletBuffer; }
    
    nvrhi::BufferHandle instanceDataBuffer() const noexcept { return m_instanceBuffer.gpuBuffer(m_frameIndex); }
    nvrhi::BufferHandle debugBuffer() const noexcept { return m_debugPrimitives.gpuBuffer(m_frameIndex); }
    nvrhi::BufferHandle frameDataBuffer() const noexcept { return m_frameDataBuffer.gpuBuffer(m_frameIndex); }
    nvrhi::BufferHandle instancedBatchesBuffer() const noexcept { return m_instancedBatchesPayloadBuffer.gpuBuffer(m_frameIndex); }

  private:
    void updateInstancedBatchesPayload(const core::SceneRenderInfo&);

    nvrhi::IDevice* m_device;
    size_t m_frameIndex = 0;

    TextResources m_textResources;
    CMeshletResources m_meshletBuffer;
    DebugPrimitivesBuffer m_debugPrimitives;
    InstanceBuffer m_instanceBuffer;
    FrameDataBuffer m_frameDataBuffer;
    InstancedBatchesPayloadBuffer m_instancedBatchesPayloadBuffer;

    FVector<InstancedBatchPayload> m_instancedBatches;
  };
}
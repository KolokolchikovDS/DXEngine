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


namespace gfx
{
  constexpr size_t c_initialDebugLinesCapacity        = 1024;
  constexpr size_t c_initialInstanceCapacity          = 1000 * 1024;

  
  export class CRenderResourceManager
  {
    using DebugPrimitivesBuffer         = CDynamicBuffer<DebugLineRenderItem, core::c_numFlyFrames>;
    using InstanceBuffer                = CDynamicBuffer<InstanceData, core::c_numFlyFrames>;
    using InstancedBatchesPayloadBuffer = CDynamicBuffer<InstancedBatchPayload, core::c_numFlyFrames>;
    using FrameDataBuffer               = CConstantBuffer<FrameData, core::c_numFlyFrames>;

  public:
    explicit CRenderResourceManager(nvrhi::IDevice* pDevice)
      : m_device{pDevice},
        m_textResources{m_device},
        m_meshletBuffer{m_device},
        m_debugPrimitives{pDevice, EBufferType::Structured, "Debug Lines Render Queue", c_initialDebugLinesCapacity},
        m_instanceBuffer{pDevice, EBufferType::Structured, "Instance Data", c_initialInstanceCapacity},
        m_frameDataBuffer{pDevice,  "Frame Data"},
        m_instancedBatchesPayloadBuffer{pDevice, EBufferType::Structured, "Instanced Batches Data", c_initialInstanceCapacity}
    {
    }

    InstanceBuffer& instanceDataBuffer() noexcept { return m_instanceBuffer; }
    const InstanceBuffer& instanceDataBuffer() const noexcept { return m_instanceBuffer; }

    TextResources& textResources() noexcept { return m_textResources; }
    const TextResources& textResources() const noexcept { return m_textResources; }

    CMeshletResources& meshletBuffer() noexcept { return m_meshletBuffer; }
    const CMeshletResources& meshletBuffer() const noexcept { return m_meshletBuffer; }

    DebugPrimitivesBuffer& debugBuffer() noexcept { return m_debugPrimitives; }
    const DebugPrimitivesBuffer& debugBuffer() const noexcept { return m_debugPrimitives; }

    FrameDataBuffer& frameDataBuffer() noexcept { return m_frameDataBuffer; }
    const FrameDataBuffer& frameDataBuffer() const noexcept { return m_frameDataBuffer; }
    
    InstancedBatchesPayloadBuffer& instancedBatchesBuffer() noexcept { return m_instancedBatchesPayloadBuffer; }
    const InstancedBatchesPayloadBuffer& instancedBatchesBuffer() const noexcept { return m_instancedBatchesPayloadBuffer; }
  
  private:
    nvrhi::IDevice* m_device;

    TextResources m_textResources;
    CMeshletResources m_meshletBuffer;
    DebugPrimitivesBuffer m_debugPrimitives;
    InstanceBuffer m_instanceBuffer;
    FrameDataBuffer m_frameDataBuffer;
    InstancedBatchesPayloadBuffer m_instancedBatchesPayloadBuffer;
  };
}
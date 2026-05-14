module;
#include <nvrhi/nvrhi.h>
#include <d3d12.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.Resources.Buffers.Manager;

import Engine.Graphics.MeshletBuffer;
import Engine.Graphics.Resources.Utils;
import Engine.Graphics.Resources.Utils.StaticStructuredBuffer;
import Engine.Graphics.Resources.Utils.DynamicBuffer;
import Engine.Graphics.Core.Types;
import Engine.Graphics.Core.GpuProfiler;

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
  export using GlyphVertexType   = Vec2;
  export using GlyphTriangleType = Vec3UI;

  constexpr size_t c_initialGlyphsVerticesCapacity    = 10 * 1024;
  constexpr size_t c_initialGlyphsTrianglesCapacity   = 10 * 1024;
  constexpr size_t c_initialGlyphsCapacity            = 1024;
  constexpr size_t c_initialRenderQueueGlyphsCapacity = 1024;
  constexpr size_t c_initialDebugLinesCapacity        = 1024;
  
  constexpr size_t c_initialInstanceCapacity          = 1000 * 1024;


  // TODO: It needs to be moved into a separate file and implemented similarly to CMeshletBuffer.
  export struct TextBuffers
  {
    explicit TextBuffers(nvrhi::IDevice* pDevice)
      : glyphVertexBuffer{pDevice, EBufferType::Structured, "Glyph vertexes ", c_initialGlyphsVerticesCapacity},
        glyphTrianglesBuffer{pDevice, EBufferType::Structured, "Glyph triangles", c_initialGlyphsTrianglesCapacity},
        glyphPerPrimitiveBuffer{pDevice, EBufferType::Structured, "Glyph per primitive", c_initialGlyphsTrianglesCapacity},
        glypletInfoBuffer{pDevice, EBufferType::Structured, "Glyphlet info", c_initialGlyphsCapacity},
        textRenderQueueBuffer{pDevice, EBufferType::Structured, "Text Render Queue", c_initialRenderQueueGlyphsCapacity}
    {
    }

    CDynamicBuffer<GlyphVertexType, 1> glyphVertexBuffer;
    CDynamicBuffer<GlyphTriangleType, 1> glyphTrianglesBuffer;
    CDynamicBuffer<core::EGlyphPrimitiveType, 1> glyphPerPrimitiveBuffer;
    CDynamicBuffer<core::GlyphletInfo, 1> glypletInfoBuffer;
    CDynamicBuffer<core::CharacterRenderInfo, core::c_numFlyFrames> textRenderQueueBuffer;
  };


  export class CGpuBuffersManager
  {
    using DebugPrimitivesBuffer         = CDynamicBuffer<DebugLineRenderItem, core::c_numFlyFrames>;
    using InstanceBuffer                = CDynamicBuffer<InstanceData, core::c_numFlyFrames>;
    using InstancedBatchesPayloadBuffer = CDynamicBuffer<InstancedBatchPayload, core::c_numFlyFrames>;
    using FrameDataBuffer               = CDynamicBuffer<FrameData, core::c_numFlyFrames>;
    using MonitorDataBuffer             = CDynamicBuffer<MonitorData, core::c_numFlyFrames>;

  public:
    explicit CGpuBuffersManager(nvrhi::IDevice* pDevice)
      : m_device{pDevice},
        m_textBuffers{m_device},
        m_meshletBuffer{m_device},
        m_debugPrimitives{pDevice, EBufferType::Structured, "Debug Lines Render Queue", c_initialDebugLinesCapacity},
        m_instanceBuffer{pDevice, EBufferType::Structured, "Instance Data", c_initialInstanceCapacity},
        m_frameDataBuffer{pDevice, EBufferType::Structured, "Frame Data", 1},
        m_monitorBuffer{pDevice, EBufferType::Structured, "Monitor Data", 1},
        m_instancedBatchesPayloadBuffer{pDevice, EBufferType::Structured, "Instanced Batches Data", c_initialInstanceCapacity}
    {
    }

    InstanceBuffer& instanceDataBuffer() noexcept { return m_instanceBuffer; }
    const InstanceBuffer& instanceDataBuffer() const noexcept { return m_instanceBuffer; }

    TextBuffers& textBuffer() noexcept { return m_textBuffers; }
    const TextBuffers& textBuffer() const noexcept { return m_textBuffers; }

    CMeshletBuffer& meshletBuffer() noexcept { return m_meshletBuffer; }
    const CMeshletBuffer& meshletBuffer() const noexcept { return m_meshletBuffer; }

    DebugPrimitivesBuffer& debugBuffer() noexcept { return m_debugPrimitives; }
    const DebugPrimitivesBuffer& debugBuffer() const noexcept { return m_debugPrimitives; }

    FrameDataBuffer& frameDataBuffer() noexcept { return m_frameDataBuffer; }
    const FrameDataBuffer& frameDataBuffer() const noexcept { return m_frameDataBuffer; }

    MonitorDataBuffer& monitorDataBuffer() noexcept { return m_monitorBuffer; }
    const MonitorDataBuffer& monitorDataBuffer() const noexcept { return m_monitorBuffer; }

    InstancedBatchesPayloadBuffer& instancedBatchesBuffer() noexcept { return m_instancedBatchesPayloadBuffer; }
    const InstancedBatchesPayloadBuffer& instancedBatchesBuffer() const noexcept { return m_instancedBatchesPayloadBuffer; }

    void updateTextBuffers(
        const FVector<GlyphVertexType>& vertices,
        FVector<GlyphTriangleType> triangles,
        FVector<core::EGlyphPrimitiveType> types,
        FVector<core::GlyphletInfo> info)
    {
      auto cmdList = m_device->createCommandList();
      cmdList->open();
      {
        ProfileGpuCmdList pf{cmdList, __FUNCTION__, c_gpuColor};

        m_textBuffers.glyphVertexBuffer.updateData(cmdList, 0, vertices);
        m_textBuffers.glyphTrianglesBuffer.updateData(cmdList, 0, triangles);
        m_textBuffers.glyphPerPrimitiveBuffer.updateData(cmdList, 0, types);
        m_textBuffers.glypletInfoBuffer.updateData(cmdList, 0, info);
      }

      cmdList->close();
      m_device->executeCommandList(cmdList);
    }

  private:
    nvrhi::IDevice* m_device;

    TextBuffers m_textBuffers;
    CMeshletBuffer m_meshletBuffer;
    DebugPrimitivesBuffer m_debugPrimitives;
    InstanceBuffer m_instanceBuffer;
    FrameDataBuffer m_frameDataBuffer;
    MonitorDataBuffer m_monitorBuffer;
    InstancedBatchesPayloadBuffer m_instancedBatchesPayloadBuffer;
  };
}
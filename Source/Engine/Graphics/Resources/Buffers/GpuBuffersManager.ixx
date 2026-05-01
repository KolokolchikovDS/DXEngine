module;
#include <nvrhi/nvrhi.h>
#include <d3d12.h>
#include <Types/SharedRenderTypes.h>
export module Engine.Graphics.Resources.Buffers.Manager;

import Engine.Graphics.MeshletBuffer;
import Engine.Graphics.Resources.Utils;
import Engine.Graphics.Resources.Utils.StaticStructuredBuffer;
import Engine.Graphics.Resources.Utils.DynamicStructuredBuffer;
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

  export constexpr uint32 c_maxGlyphsVertices    = 16'384;
  export constexpr uint32 c_maxGlyphsTriangles   = 16'384;
  export constexpr uint32 c_maxGlyphs            = 1024;
  export constexpr uint32 c_maxRenderQueueGlyphs = 2048;

  export using InstanceDataBuffer = CDynamicStructuredBuffer<core::GpuInstanceData, core::c_numFlyFrames>;

  // TODO: need to implement dynamically resizable buffers.
  export using GlyphVertexBuffer       = CStaticStructuredBuffer<GlyphVertexType>;
  export using GlyphTrianglesBuffer    = CStaticStructuredBuffer<GlyphTriangleType>;
  export using GlyphPerPrimitiveBuffer = CStaticStructuredBuffer<core::EGlyphPrimitiveType>;
  export using GlypletInfoBuffer       = CStaticStructuredBuffer<core::GlyphletInfo>;
  export using TextRenderQueueBuffer   = CStaticStructuredBuffer<core::CharacterRenderInfo, core::c_numFlyFrames>;


  export constexpr uint32 c_maxDebugLines = 2560;
  export using DebugLinesBuffer           = CStaticStructuredBuffer<DebugLineRenderItem, core::c_numFlyFrames>;

  export struct InstanceBuffers
  {
    explicit InstanceBuffers(nvrhi::IDevice* pDevice)
      : instanceDataBuffer{pDevice, "Instance Data"}
    {
    }

    InstanceDataBuffer instanceDataBuffer;
  };

  export struct TextBuffers
  {
    explicit TextBuffers(nvrhi::IDevice* pDevice)
      : glyphVertexBuffer{pDevice, "Glyph vertexes ", c_maxGlyphsVertices},
        glyphTrianglesBuffer{pDevice, "Glyph triangles", c_maxGlyphsTriangles},
        glyphPerPrimitiveBuffer{pDevice, "Glyph per primitive", c_maxGlyphsTriangles},
        glypletInfoBuffer{pDevice, "Glyphlet info", c_maxGlyphs},
        textRenderQueueBuffer{pDevice, "Text Render Queue", c_maxRenderQueueGlyphs}
    {
    }

    GlyphVertexBuffer glyphVertexBuffer;
    GlyphTrianglesBuffer glyphTrianglesBuffer;
    GlyphPerPrimitiveBuffer glyphPerPrimitiveBuffer;
    GlypletInfoBuffer glypletInfoBuffer;
    TextRenderQueueBuffer textRenderQueueBuffer;
  };

  export struct DebugPrimitivesBuffer
  {
    explicit DebugPrimitivesBuffer(nvrhi::IDevice* pDevice)
      : linesRenderQueue{pDevice, "Debug Lines Render Queue", c_maxDebugLines}
    {
    }

    DebugLinesBuffer linesRenderQueue;
  };

  export class CGpuBuffersManager
  {
  public:
    explicit CGpuBuffersManager(nvrhi::IDevice* pDevice)
      : m_device{pDevice},
        m_instanceBuffers{m_device},
        m_textBuffers{m_device},
        m_meshletBuffer{m_device},
        m_debugPrimitives{m_device}
    {
    }

    InstanceBuffers& instanceBuffers() noexcept { return m_instanceBuffers; }
    const InstanceBuffers& instanceBuffers() const noexcept { return m_instanceBuffers; }

    TextBuffers& textBuffers() noexcept { return m_textBuffers; }
    const TextBuffers& textBuffers() const noexcept { return m_textBuffers; }

    CMeshletBuffer& meshletBuffer() noexcept { return m_meshletBuffer; }
    const CMeshletBuffer& meshletBuffer() const noexcept { return m_meshletBuffer; }

    DebugPrimitivesBuffer& debugBuffer() noexcept { return m_debugPrimitives; }
    const DebugPrimitivesBuffer& debugBuffer() const noexcept { return m_debugPrimitives; }

    void updateTextBuffers(
        const FVector<GlyphVertexType>& vertices,
        FVector<gfx::GlyphTriangleType> triangles,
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

    InstanceBuffers m_instanceBuffers;
    TextBuffers m_textBuffers;
    CMeshletBuffer m_meshletBuffer;
    DebugPrimitivesBuffer m_debugPrimitives;
  };
}
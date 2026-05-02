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
  export constexpr uint32 c_maxDebugLines = 2560;

  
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

    CStaticStructuredBuffer<GlyphVertexType, 1> glyphVertexBuffer;
    CStaticStructuredBuffer<GlyphTriangleType, 1> glyphTrianglesBuffer;
    CStaticStructuredBuffer<core::EGlyphPrimitiveType, 1> glyphPerPrimitiveBuffer;
    CStaticStructuredBuffer<core::GlyphletInfo, 1> glypletInfoBuffer;
    CStaticStructuredBuffer<core::CharacterRenderInfo, core::c_numFlyFrames> textRenderQueueBuffer;
  };
  

  export class CGpuBuffersManager
  {
  public:
    explicit CGpuBuffersManager(nvrhi::IDevice* pDevice)
      : m_device{pDevice},
        m_instanceBuffer{pDevice, "Instance Data", 1024},
        m_textBuffers{m_device},
        m_meshletBuffer{m_device},
        m_debugPrimitives{pDevice, "Debug Lines Render Queue", c_maxDebugLines}
    {
    }

    CDynamicStructuredBuffer<core::GpuInstanceData, core::c_numFlyFrames>& instanceBuffers() noexcept { return m_instanceBuffer; }
    const CDynamicStructuredBuffer<core::GpuInstanceData, core::c_numFlyFrames>& instanceBuffers() const noexcept { return m_instanceBuffer; }

    TextBuffers& textBuffers() noexcept { return m_textBuffers; }
    const TextBuffers& textBuffers() const noexcept { return m_textBuffers; }

    CMeshletBuffer& meshletBuffer() noexcept { return m_meshletBuffer; }
    const CMeshletBuffer& meshletBuffer() const noexcept { return m_meshletBuffer; }

    CDynamicStructuredBuffer<DebugLineRenderItem, core::c_numFlyFrames>& debugBuffer() noexcept { return m_debugPrimitives; }
    const CDynamicStructuredBuffer<DebugLineRenderItem, core::c_numFlyFrames>& debugBuffer() const noexcept { return m_debugPrimitives; }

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
    
    CDynamicStructuredBuffer<core::GpuInstanceData, core::c_numFlyFrames> m_instanceBuffer;
    TextBuffers m_textBuffers;
    CMeshletBuffer m_meshletBuffer;
    CDynamicStructuredBuffer<DebugLineRenderItem, core::c_numFlyFrames> m_debugPrimitives;
  };
}
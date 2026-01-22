module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Resources.Buffers.Manager;

import Engine.Graphics.Resources.Buffers.GpuMesh;
import Engine.Graphics.MeshletBuffer;
import Engine.Graphics.Resources.Utils;
import Engine.Graphics.Resources.Utils.StaticStructuredBuffer;
import Engine.Graphics.Core.Types;

import Engine.Foundation.InstanceId;
import Engine.Foundation.Constants;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;
import Engine.Foundation.Math;
import Engine.Foundation.TextTypes;


namespace gfx
{
  export using GlyphVertexType   = Vec2;
  export using GlyphTriangleType = Vec3UI;

  export constexpr uint32 c_maxGlyphsVertices    = 16'384;
  export constexpr uint32 c_maxGlyphsTriangles   = 16'384;
  export constexpr uint32 c_maxGlyphs            = 1024;
  export constexpr uint32 c_maxRenderQueueGlyphs = 2048;

  // TODO: need to implement dynamically resizable buffers.
  export using InstanceDataBuffer    = CStaticStructuredBuffer<core::SGpuInstanceData, core::c_numFrameBuffers, core::c_maxInstances>;
  export using InstanceIndicesBuffer = CStaticStructuredBuffer<core::CInstanceId, core::c_numFrameBuffers, core::c_maxInstances>;

  // TODO: need to implement dynamically resizable buffers.
  export using GlyphVertexBuffer = CStaticStructuredBuffer<GlyphVertexType, 1, c_maxGlyphsVertices>;
  export using GlyphTrianglesBuffer = CStaticStructuredBuffer<GlyphTriangleType, 1, c_maxGlyphsTriangles>;
  export using GlyphPerPrimitiveBuffer = CStaticStructuredBuffer<core::EGlyphPrimitiveType, 1, c_maxGlyphsTriangles>;
  export using GlypletInfoBuffer = CStaticStructuredBuffer<core::SGlyphletInfo, 1, c_maxGlyphs>;
  export using TextRenderQueueBuffer = CStaticStructuredBuffer<core::SCharacterRenderInfo, core::c_numFrameBuffers, c_maxRenderQueueGlyphs>;


  export constexpr uint32 c_maxDebugLines = 2560;
  export using DebugLinesBuffer           = CStaticStructuredBuffer<SDebugLineRenderItem, core::c_numFrameBuffers, c_maxDebugLines>;

  export struct SInstanceBuffers
  {
    explicit SInstanceBuffers(nvrhi::IDevice* pDevice)
      : instanceDataBuffer{pDevice, "Instance Data "},
        instanceIndicesBuffer{pDevice, "Instance Indices "}
    {
    }

    InstanceDataBuffer instanceDataBuffer;
    InstanceIndicesBuffer instanceIndicesBuffer;
  };

  export struct STextBuffers
  {
    explicit STextBuffers(nvrhi::IDevice* pDevice)
      : glyphVertexBuffer{pDevice, "Glyph vertexes "},
        glyphTrianglesBuffer{pDevice, "Glyph triangles"},
        glyphPerPrimitiveBuffer{pDevice, "Glyph per primitive"},
        glypletInfoBuffer{pDevice, "Glyphlet info"},
        textRenderQueueBuffer{pDevice, "Text Render Queue"}
    {
    }

    GlyphVertexBuffer glyphVertexBuffer;
    GlyphTrianglesBuffer glyphTrianglesBuffer;
    GlyphPerPrimitiveBuffer glyphPerPrimitiveBuffer;
    GlypletInfoBuffer glypletInfoBuffer;
    TextRenderQueueBuffer textRenderQueueBuffer;
  };

  export struct SDebugPrimitivesBuffer
  {
    explicit SDebugPrimitivesBuffer(nvrhi::IDevice* pDevice)
      : linesRenderQueue{pDevice, "Debug Lines Render Queue"}
    {
    }


    DebugLinesBuffer linesRenderQueue;
  };

  export class CGpuBuffersManager
  {
  public:
    explicit CGpuBuffersManager(nvrhi::IDevice* pDevice)
      : m_meshBuffer{pDevice},
        m_instanceBuffers{pDevice},
        m_textBuffers{pDevice},
        m_meshletBuffer{pDevice},
        m_debugPrimitives{pDevice}
    {
    }

    CGpuMeshBuffer& meshBuffer() noexcept { return m_meshBuffer; }
    const CGpuMeshBuffer& meshBuffer() const noexcept { return m_meshBuffer; }

    SInstanceBuffers& instanceBuffers() noexcept { return m_instanceBuffers; }
    const SInstanceBuffers& instanceBuffers() const noexcept { return m_instanceBuffers; }

    STextBuffers& textBuffers() noexcept { return m_textBuffers; }
    const STextBuffers& textBuffers() const noexcept { return m_textBuffers; }

    CMeshletBuffer& meshletBuffer() noexcept { return m_meshletBuffer; }
    const CMeshletBuffer& meshletBuffer() const noexcept { return m_meshletBuffer; }

    SDebugPrimitivesBuffer& debugBuffer() noexcept { return m_debugPrimitives; }
    const SDebugPrimitivesBuffer& debugBuffer() const noexcept { return m_debugPrimitives; }


  private:
    CGpuMeshBuffer m_meshBuffer;
    SInstanceBuffers m_instanceBuffers;
    STextBuffers m_textBuffers;
    CMeshletBuffer m_meshletBuffer;
    SDebugPrimitivesBuffer m_debugPrimitives;
  };
}
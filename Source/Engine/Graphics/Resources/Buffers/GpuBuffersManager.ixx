module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Resources.Buffers.Manager;

import Engine.Graphics.Resources.Buffers.GpuMesh;
import Engine.Graphics.Resources.Utils;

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

  // TODO: test code, need resizable buffers
  export using MeshletBuffer          = CStaticStructuredBuffer<core::SMeshlet, 1, 16384>;
  export using MeshletVerticesBuffer  = CStaticStructuredBuffer<uint32, 1, 128000>;
  export using MeshletTrianglesBuffer = CStaticStructuredBuffer<uint32, 1, 128000>;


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

  export struct SMeshletBuffers
  {
    explicit SMeshletBuffers(nvrhi::IDevice* pDevice)
      : m_meshletBuffer{pDevice, "Meshlets"},
        m_meshletVerticesBuffer{pDevice, "Meshlet Vertices"},
        m_meshletTrianglesBuffer{pDevice, "Meshlet Triangles"}
    {
    }

    MeshletBuffer m_meshletBuffer;
    MeshletVerticesBuffer m_meshletVerticesBuffer;
    MeshletTrianglesBuffer m_meshletTrianglesBuffer;
  };


  export class CGpuBuffersManager
  {
  public:
    explicit CGpuBuffersManager(nvrhi::IDevice* pDevice)
      : m_meshBuffer{pDevice},
        m_instanceBuffers{pDevice},
        m_textBuffers{pDevice},
        m_meshletBuffers{pDevice}
    {
    }

    CGpuMeshBuffer& meshBuffer() noexcept { return m_meshBuffer; }
    const CGpuMeshBuffer& meshBuffer() const noexcept { return m_meshBuffer; }

    SInstanceBuffers& instanceBuffers() noexcept { return m_instanceBuffers; }
    const SInstanceBuffers& instanceBuffers() const noexcept { return m_instanceBuffers; }

    STextBuffers& textBuffers() noexcept { return m_textBuffers; }
    const STextBuffers& textBuffers() const noexcept { return m_textBuffers; }

    SMeshletBuffers& meshletBuffers() noexcept { return m_meshletBuffers; }
    const SMeshletBuffers& meshletBuffers() const noexcept { return m_meshletBuffers; }

  private:
    CGpuMeshBuffer m_meshBuffer;
    SInstanceBuffers m_instanceBuffers;
    STextBuffers m_textBuffers;
    SMeshletBuffers m_meshletBuffers;
  };
}
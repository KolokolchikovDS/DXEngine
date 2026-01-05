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
  export constexpr uint32 c_maxGlyphsVertices = 16'384;
  export constexpr uint32 c_maxGlyphsTriangles = 16'384;
  export constexpr uint32 c_maxGlyphs = 1024;
  export constexpr uint32 c_maxRenderQueueGlyphs = 2048;
  
  export using InstanceDataBuffer    = CStructuredBuffer<core::SGpuInstanceData, core::c_numFrameBuffers, core::c_maxInstances>;
  export using InstanceIndicesBuffer = CStructuredBuffer<core::CInstanceId, core::c_numFrameBuffers, core::c_maxInstances>;

  export using GlyphVertexBuffer       = CStructuredBuffer<Vec2, 1, c_maxGlyphsVertices>; 
  export using GlyphIndexBuffer        = CStructuredBuffer<Vec3UI, 1, c_maxGlyphsTriangles>;
  export using GlyphPerPrimitiveBuffer = CStructuredBuffer<core::EGlyphPrimitiveType, 1, c_maxGlyphsTriangles>;
  export using GlypletInfoBuffer       = CStructuredBuffer<core::SGlyphletInfo, 1, c_maxGlyphs>;
  export using TextRenderQueueBuffer   = CStructuredBuffer<core::SCharacterRenderInfo, 1, c_maxRenderQueueGlyphs>;

  export class CGpuBuffersManager
  {
  public:
    explicit CGpuBuffersManager(nvrhi::IDevice* pDevice)
      : m_device{pDevice},
        m_gpuMeshBuffer{pDevice},
        m_instanceDataBuffer{m_device, "Instance Data "},
        m_instanceIndicesBuffer{m_device, "Instance Indices "},
        m_glyphVertexBuffer{m_device, "Glyph vertexes "},
        m_glyphIndexBuffer{m_device, "Glyph indexes"},
        m_glyphPerPrimitiveBuffer{m_device, "Glyph per primitive"},
        m_glypletInfoBuffer{m_device, "Glyphlet info"},
        m_textRenderQueueBuffer{m_device, "Text Render Queue"}
    {}

    nvrhi::DeviceHandle m_device;

    CGpuMeshBuffer m_gpuMeshBuffer;
    InstanceDataBuffer m_instanceDataBuffer;
    InstanceIndicesBuffer m_instanceIndicesBuffer;

    // Text buffers
    GlyphVertexBuffer m_glyphVertexBuffer;
    GlyphIndexBuffer m_glyphIndexBuffer;
    GlyphPerPrimitiveBuffer m_glyphPerPrimitiveBuffer;
    GlypletInfoBuffer m_glypletInfoBuffer;
    TextRenderQueueBuffer m_textRenderQueueBuffer;
  };
}
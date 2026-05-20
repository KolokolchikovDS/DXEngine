module;
#include <nvrhi/nvrhi.h>
#include <d3d12.h>
#include <Core/CheckMacros.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.TextResources;

import Engine.Graphics.DynamicBuffer;
import Engine.Graphics.Core.GpuProfiler;

import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.TextTypes;
import Engine.Foundation.Constants;


namespace gfx
{
  export using GlyphVertexType   = Vec2;
  export using GlyphTriangleType = Vec3UI;

  constexpr size_t c_initialGlyphsVerticesCapacity    = 1024;
  constexpr size_t c_initialGlyphsTrianglesCapacity   = 1024;
  constexpr size_t c_initialGlyphsCapacity            = 1024;
  constexpr size_t c_initialRenderQueueGlyphsCapacity = 1024;


  export struct TextResources
  {
    explicit TextResources(nvrhi::IDevice* pDevice)
      : m_device{pDevice},
        m_glyphVertexBuffer{pDevice, EBufferType::Structured, "Glyph vertexes ", c_initialGlyphsVerticesCapacity},
        m_glyphTrianglesBuffer{pDevice, EBufferType::Structured, "Glyph triangles", c_initialGlyphsTrianglesCapacity},
        m_glyphPerPrimitiveBuffer{pDevice, EBufferType::Structured, "Glyph per primitive", c_initialGlyphsTrianglesCapacity},
        m_glypletInfoBuffer{pDevice, EBufferType::Structured, "Glyphlet info", c_initialGlyphsCapacity},
        m_textRenderQueueBuffer{pDevice, EBufferType::Structured, "Text Render Queue", c_initialRenderQueueGlyphsCapacity}
    {
    }

    void allocateFont(
        const FVector<GlyphVertexType>& vertices,
        const FVector<GlyphTriangleType>& triangles,
        const FVector<core::EGlyphPrimitiveType>& types,
        FVector<core::GlyphletInfo>& info)
    {
      const auto verticesBase = static_cast<uint32>(m_glyphVertexBuffer.size());
      const auto trianglesBase = static_cast<uint32>(m_glyphTrianglesBuffer.size());
      
      auto cmdList = m_device->createCommandList();
      cmdList->open();
      {
        ProfileGpuCmdList pf{cmdList, __FUNCTION__, c_gpuColor};

        m_glyphVertexBuffer.appendData(cmdList,  vertices);
        m_glyphTrianglesBuffer.appendData(cmdList,  triangles);
        m_glyphPerPrimitiveBuffer.appendData(cmdList,  types);
        
        for (auto& glyph : info)
        {
          glyph.vertexBaseIndex = verticesBase + glyph.vertexBaseIndex;
          glyph.triangleBaseIndex = trianglesBase + glyph.triangleBaseIndex;
        }
        m_glypletInfoBuffer.appendData(cmdList, info);
      }

      cmdList->close();
      m_device->executeCommandList(cmdList);
    }

    nvrhi::IDevice* m_device;

    CDynamicBuffer<GlyphVertexType> m_glyphVertexBuffer;
    CDynamicBuffer<GlyphTriangleType> m_glyphTrianglesBuffer;
    CDynamicBuffer<core::EGlyphPrimitiveType> m_glyphPerPrimitiveBuffer;
    CDynamicBuffer<core::GlyphletInfo> m_glypletInfoBuffer;

    // Todo: move to frame resources
    CDynamicBuffer<core::CharacterRenderInfo, core::c_numFlyFrames> m_textRenderQueueBuffer;
  };
}
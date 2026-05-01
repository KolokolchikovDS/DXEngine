module;
#include <nvrhi/nvrhi.h>
#include <d3d12.h>
#include <Types/SharedRenderTypes.h>
export module Engine.Graphics.Resources.Buffers.Manager;

import Engine.Graphics.Resources.Buffers.GpuMesh;
import Engine.Graphics.MeshletBuffer;
import Engine.Graphics.Resources.Utils;
import Engine.Graphics.Resources.Utils.StaticStructuredBuffer;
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

  // TODO: need to implement dynamically resizable buffers.
  export using InstanceDataBuffer    = CStaticStructuredBuffer<core::SGpuInstanceData, core::c_numFlyFrames, core::c_maxInstances>;
  export using InstanceIndicesBuffer = CStaticStructuredBuffer<core::CInstanceId, core::c_numFlyFrames, core::c_maxInstances>;

  // TODO: need to implement dynamically resizable buffers.
  export using GlyphVertexBuffer = CStaticStructuredBuffer<GlyphVertexType, 1, c_maxGlyphsVertices>;
  export using GlyphTrianglesBuffer = CStaticStructuredBuffer<GlyphTriangleType, 1, c_maxGlyphsTriangles>;
  export using GlyphPerPrimitiveBuffer = CStaticStructuredBuffer<core::EGlyphPrimitiveType, 1, c_maxGlyphsTriangles>;
  export using GlypletInfoBuffer = CStaticStructuredBuffer<core::SGlyphletInfo, 1, c_maxGlyphs>;
  export using TextRenderQueueBuffer = CStaticStructuredBuffer<core::SCharacterRenderInfo, core::c_numFlyFrames, c_maxRenderQueueGlyphs>;


  export constexpr uint32 c_maxDebugLines = 2560;
  export using DebugLinesBuffer           = CStaticStructuredBuffer<DebugLineRenderItem, core::c_numFlyFrames, c_maxDebugLines>;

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
      : m_device{pDevice},
        m_meshBuffer{m_device},
        m_instanceBuffers{m_device},
        m_textBuffers{m_device},
        m_meshletBuffer{m_device},
        m_debugPrimitives{m_device}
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
    
    void updateTextBuffers(
        const FVector<GlyphVertexType>& vertices,
        FVector<gfx::GlyphTriangleType> triangles,
        FVector<core::EGlyphPrimitiveType> types,
        FVector<core::SGlyphletInfo> info)
    {
      auto cmdList = m_device->createCommandList();
      cmdList->open();
      {
        ProfileGpuCmdList pf{cmdList, __FUNCTION__, c_gpuColor};
      
        m_textBuffers.glyphVertexBuffer.updateBufferData(cmdList, 0, vertices);
        m_textBuffers.glyphTrianglesBuffer.updateBufferData(cmdList, 0, triangles);
        m_textBuffers.glyphPerPrimitiveBuffer.updateBufferData(cmdList, 0, types);
        m_textBuffers.glypletInfoBuffer.updateBufferData(cmdList, 0, info);
      }

      cmdList->close();
      m_device->executeCommandList(cmdList);
    }

  private:
    nvrhi::IDevice* m_device;
    CGpuMeshBuffer m_meshBuffer;
    SInstanceBuffers m_instanceBuffers;
    STextBuffers m_textBuffers;
    CMeshletBuffer m_meshletBuffer;
    SDebugPrimitivesBuffer m_debugPrimitives;
  };
}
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
  export using InstanceDataBuffer    = CStructuredBuffer<core::SGpuInstanceData, core::c_numFrameBuffers, core::c_maxInstances>;
  export using InstanceIndicesBuffer = CStructuredBuffer<core::CInstanceId, core::c_numFrameBuffers, core::c_maxInstances>;

  export using GlyphVertexBuffer       = CStructuredBuffer<Vec2, 1, 1024>; // TODO: need calculate vertex count for all Glyphs
  export using GlyphIndexBuffer        = CStructuredBuffer<uint32, 1, 3072>; // TODO: need calculate triangles count for all Glyphs
  export using GlyphPerPrimitiveBuffer = CStructuredBuffer<core::ETextPrimitiveAttr, 1, 1024>;
  export using GlypletInfoBuffer       = CStructuredBuffer<core::SGlyphletInfo, 1, 256>;
  export using TextRenderQueueBuffer   = CStructuredBuffer<core::SCharacterRenderInfo, 1, 1024>;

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
    {
      // TODO: remove this test code
      FVector<Vec2> glyphPos =
      {
          {+0.000f, -1.00f},
          {+0.150f, -0.50f},
          {+0.150f, +0.00f},
          {+0.150f, +0.50f},
          {+0.000f, +1.00f},
          {-0.300f, +1.00f},
          {-0.165f, +0.50f},
          {-0.165f, +0.00f},
          {-0.165f, -0.50f},
          {-0.300f, -1.00f},
      };
      m_glyphVertexBuffer.updateBufferData(0, glyphPos);

      const FVector<uint32> glyphTriangles =
      {
          {0}, {1}, {2}, 
          {2}, {3}, {4}, 
          {5}, {6}, {7}, 
          {7}, {8}, {9}, 
          {4}, {5}, {6}, 
          {4}, {6}, {2}, 
          {6}, {7}, {2}, 
          {7}, {8}, {2}, 
          {2}, {8}, {0}, 
          {9}, {0}, {8}, 
      };
      m_glyphIndexBuffer.updateBufferData(0, glyphTriangles);

      FVector<core::ETextPrimitiveAttr> primAttr =
      {
          core::ETextPrimitiveAttr::Convex, //0
          core::ETextPrimitiveAttr::Convex, // 1
          core::ETextPrimitiveAttr::Concave, // 2
          core::ETextPrimitiveAttr::Concave, // 3
          core::ETextPrimitiveAttr::Solid, // 4
          core::ETextPrimitiveAttr::Solid, // 5
          core::ETextPrimitiveAttr::Solid, // 6
          core::ETextPrimitiveAttr::Solid, // 7
          core::ETextPrimitiveAttr::Solid, // 8
          core::ETextPrimitiveAttr::Solid, // 9
      };

      m_glyphPerPrimitiveBuffer.updateBufferData(0, primAttr);


      core::SGlyphletInfo braceGlyphletInfo;
      braceGlyphletInfo.vertexBaseIndex   = 0;
      braceGlyphletInfo.triangleBaseIndex = 0;
      braceGlyphletInfo.vertexCount       = 10;
      braceGlyphletInfo.primitiveCount    = 10;
      FVector<core::SGlyphletInfo> glyphletInfoVec;
      glyphletInfoVec.push_back(braceGlyphletInfo);
      m_glypletInfoBuffer.updateBufferData(0, glyphletInfoVec);


      FVector<core::SCharacterRenderInfo> renderQueue;
      core::SCharacterRenderInfo char1;
      char1.pos = Vec2{100.0f, 500.0f};
      char1.scale = 10.0f;
      char1.glyphIndex = 0;
      renderQueue.push_back(char1);
      
      core::SCharacterRenderInfo char2;
      char2.pos = Vec2{200.0f, 500.0f};
      char2.scale = 25.0f;
      char2.glyphIndex = 0;
      renderQueue.push_back(char2);
      
      core::SCharacterRenderInfo char3;
      char3.pos = Vec2{300.0f, 500.0f};
      char3.scale = 50.0f;
      char3.glyphIndex = 0;
      renderQueue.push_back(char3);

      core::SCharacterRenderInfo char4;
      char4.pos = Vec2{400.0f, 500.0f};
      char4.scale = 100.0f;
      char4.glyphIndex = 0;
      renderQueue.push_back(char4);

      core::SCharacterRenderInfo char5;
      char5.pos = Vec2{500.0f, 500.0f};
      char5.scale = 150.0f;
      char5.glyphIndex = 0;
      renderQueue.push_back(char5);
      
      m_textRenderQueueBuffer.updateBufferData(0, renderQueue);
    }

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
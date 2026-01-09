module;
#include <oneapi/tbb/scalable_allocator.h>
export module Engine.Runtime.Assets.Font.Manager;

import Engine.Runtime.Assets.Font.Builder;

import Engine.Graphics.Resources.Buffers.Manager;

import Engine.Foundation.TextTypes;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;

import <cassert>;


namespace asset
{
  export const FString c_testFontName = "OpenSans-Regular";

  export class CFontManager
  {
  public:
    explicit CFontManager(gfx::STextBuffers& textBuffers)
      : m_textBuffers{textBuffers}
    {
      buildFontGlyphs(c_testFontName);
    }

    bool containsFont(const FString& fontName) const { return m_fontData.contains(fontName); }
    const core::SFontData& fontData(const FString& fontName) const { return m_fontData.at(fontName); }

  private:
    void buildFontGlyphs(const FString& fontName)
    {
      auto fontRawData = loadFont(fontName);

      core::SFontData result;
      result.name         = std::move(fontRawData.name);
      result.metaData     = std::move(fontRawData.metaData);

      FVector<gfx::GlyphVertexType> vertices;
      FVector<gfx::GlyphTriangleType> triangles;
      FVector<core::EGlyphPrimitiveType> primitiveTypes;
      FVector<core::SGlyphletInfo> glyphlets;

      const float scaleFactor = 1.0f / static_cast<float>(result.metaData.unitsPerEm);

      for (auto& [key, kern] : fontRawData.kerningTable)
        result.kerningTable.emplace(key, static_cast<float>(kern) * scaleFactor);

      for (auto& [unicode, rawData] : fontRawData.glyphsRawData)
      {
        auto& [mesh, layout] = rawData;
        assert(mesh.triangles.size() == mesh.primitiveTypes.size());

        core::SGlyphletInfo glyphlet;
        glyphlet.vertexBaseIndex   = vertices.size();
        glyphlet.triangleBaseIndex = triangles.size();
        glyphlet.vertexCount       = mesh.vertices.size();
        glyphlet.primitiveCount    = mesh.triangles.size();

        

        for (const auto& v : mesh.vertices)
          vertices.push_back(Vec2{v.x() * scaleFactor, -v.y() * scaleFactor});

        triangles.append_range(mesh.triangles);
        primitiveTypes.append_range(mesh.primitiveTypes);
        glyphlets.push_back(std::move(glyphlet));

        core::SGlyphRenderData grd;
        grd.index = glyphlets.size() - 1;

        grd.layout.advanceWidth    = layout.advanceWidth * scaleFactor;
        grd.layout.leftSideBearing = layout.leftSideBearing * scaleFactor;
        grd.layout.glyphCenter     = layout.glyphCenter * scaleFactor;

        result.glyphsRenderData.emplace(unicode, std::move(grd));
      }

      //TODO: Implement loading multiple fonts. Currently, each new font overwrites the buffers of the old one.
      m_textBuffers.glyphVertexBuffer.updateBufferData(0, vertices);
      m_textBuffers.glyphTrianglesBuffer.updateBufferData(0, triangles);
      m_textBuffers.glyphPerPrimitiveBuffer.updateBufferData(0, primitiveTypes);
      m_textBuffers.glypletInfoBuffer.updateBufferData(0, glyphlets);

      m_fontData.emplace(result.name, std::move(result));
    }

    gfx::STextBuffers& m_textBuffers;
    FHashFlatMap<FString, core::SFontData> m_fontData;
  };
}
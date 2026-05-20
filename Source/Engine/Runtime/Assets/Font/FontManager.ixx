module;
#include <oneapi/tbb/scalable_allocator.h>
export module Engine.Runtime.Assets.Font.Manager;

import Engine.Runtime.Assets.Font.Builder;

import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.TextResources;

import Engine.Foundation.TextTypes;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.Logger;

import <cassert>;


namespace asset
{
  export const FString c_testFontName = "PTN77F";

  export class CFontManager
  {
  public:
    explicit CFontManager(gfx::CRenderResourceManager& buffs)
      : m_gpuBuffers{buffs}
    {
      buildFontGlyphs(c_testFontName);
    }

    bool containsFont(const FString& fontName) const { return m_fontData.contains(fontName); }
    const core::FontData& fontData(const FString& fontName) const { return m_fontData.at(fontName); }

  private:
    void buildFontGlyphs(const FString& fontName)
    {
      auto fontRawData = loadFont(fontName);

      if (fontRawData.metaData.unitsPerEm == 0)
      {
        logError("buildFontGlyphs: build font ", fontName, "failed. UnitsPerEm is equal 0.");
        return;
      }

      core::FontData result;
      result.name = std::move(fontRawData.name);

      FVector<gfx::GlyphVertexType> vertices;
      FVector<gfx::GlyphTriangleType> triangles;
      FVector<core::EGlyphPrimitiveType> primitiveTypes;
      FVector<core::GlyphletInfo> glyphlets;

      const float scaleFactor = 1.0f / static_cast<float>(fontRawData.metaData.unitsPerEm);

      result.metaData.unitsPerEm = fontRawData.metaData.unitsPerEm;
      result.metaData.ascender   = fontRawData.metaData.ascender * scaleFactor;
      result.metaData.descender  = fontRawData.metaData.descender * scaleFactor * -1.0f;
      result.metaData.lineGap    = fontRawData.metaData.lineGap * scaleFactor;

      for (auto& [key, kern] : fontRawData.kerningTable)
        result.kerningTable.emplace(key, static_cast<float>(kern) * scaleFactor);

      for (auto& [unicode, rawData] : fontRawData.glyphsRawData)
      {
        auto& [mesh, layout] = rawData;
        assert(mesh.triangles.size() == mesh.primitiveTypes.size());

        core::GlyphletInfo glyphlet;
        glyphlet.vertexBaseIndex   = static_cast<uint32>(vertices.size());
        glyphlet.triangleBaseIndex = static_cast<uint32>(triangles.size());
        glyphlet.vertexCount       = static_cast<uint32>(mesh.vertices.size());
        glyphlet.primitiveCount    = static_cast<uint32>(mesh.triangles.size());

        for (const auto& v : mesh.vertices)
          vertices.push_back(Vec2{v.x() * scaleFactor, -v.y() * scaleFactor});

        triangles.append_range(mesh.triangles);
        primitiveTypes.append_range(mesh.primitiveTypes);
        glyphlets.push_back(std::move(glyphlet));

        core::GlyphRenderData grd;
        grd.index = static_cast<uint32>(glyphlets.size()) - 1;

        grd.layout.advanceWidth    = layout.advanceWidth * scaleFactor;
        grd.layout.leftSideBearing = layout.leftSideBearing * scaleFactor;
        grd.layout.glyphCenter     = layout.glyphCenter * scaleFactor;

        result.glyphsRenderData.emplace(unicode, std::move(grd));
      }

      //TODO: Implement loading multiple fonts. Currently, each new font overwrites the buffers of the old one.
      m_gpuBuffers.textResources().updateTextBuffers(vertices, triangles, primitiveTypes, glyphlets);

      m_fontData.emplace(result.name, std::move(result));
    }

    gfx::CRenderResourceManager& m_gpuBuffers;
    FHashFlatMap<FString, core::FontData> m_fontData;
  };
}
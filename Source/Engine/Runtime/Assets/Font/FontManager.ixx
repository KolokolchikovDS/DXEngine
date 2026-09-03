module;
#include <oneapi/tbb/scalable_allocator.h>
#include <cassert>
#include <algorithm>
#include <array>
export module Engine.Runtime.Assets.Font.Manager;

import Engine.Runtime.Assets.Font.Builder;

import Engine.Graphics.RenderResourceManager;

import Engine.Foundation.TextTypes;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.Logger;


namespace asset
{
  export const FString c_defaultFont = "PTN77F";

  export class CFontManager
  {
  public:
    explicit CFontManager(gfx::CRenderResourceManager& resources)
      : m_gpuResourceManager{resources}
    {
    }

    bool containsFont(const FString& fontName) const { return m_fontData.contains(fontName); }
    const core::FontData& fontData(const FString& fontName) const { return m_fontData.at(fontName); }
    FVector<FString> loadedFontNames() const
    {
      FVector<FString> result;
      result.reserve(m_fontData.size());
      for (const auto& [name, _] : m_fontData)
        result.push_back(name);
      return result;
    }
    void loadFont(const FString& fontName);

  private:
    gfx::CRenderResourceManager& m_gpuResourceManager;
    FHashFlatMap<FString, core::FontData> m_fontData;
  };

  void CFontManager::loadFont(const FString& fontName)
  {
    auto fontRawData = loadFontImpl(fontName);

    if (fontRawData.metaData.unitsPerEm == 0)
    {
      logError("buildFontGlyphs: build font ", fontName, "failed. UnitsPerEm is equal 0.");
      return;
    }

    core::FontData result;
    result.name = std::move(fontRawData.name);

    FVector<core::GlyphVertexType> vertices;
    FVector<core::GlyphTriangleType> triangles;
    FVector<core::EGlyphPrimitiveType> primitiveTypes;
    FVector<core::GlyphRenderItem> glyphlets;

    // Glyphlet buffers are shared across fonts on the GPU; the CPU indices must be global
    const uint32 glyphletBase = m_gpuResourceManager.glyphletCount();

    const float scaleFactor = 1.0f / static_cast<float>(fontRawData.metaData.unitsPerEm);

    result.metaData.unitsPerEm = fontRawData.metaData.unitsPerEm;
    result.metaData.ascender   = fontRawData.metaData.ascender * scaleFactor;
    result.metaData.descender  = fontRawData.metaData.descender * scaleFactor * -1.0f;
    result.metaData.lineGap    = fontRawData.metaData.lineGap * scaleFactor;

    for (auto& [key, kern] : fontRawData.kerningTable)
      result.kerningTable.emplace(key, static_cast<float>(kern) * scaleFactor);

    for (auto& [unicode, rawData] : fontRawData.glyphsRawData)
    {
      auto& [meshlets, layout] = rawData;

      const auto firstGlyphletIndex = static_cast<uint32>(glyphlets.size());

      for (const auto& meshlet : meshlets)
      {
        assert(meshlet.triangles.size() == meshlet.primitiveTypes.size());

        core::GlyphRenderItem glyphlet;
        glyphlet.vertexBaseIndex   = static_cast<uint32>(vertices.size());
        glyphlet.triangleBaseIndex = static_cast<uint32>(triangles.size());
        glyphlet.vertexCount       = static_cast<uint32>(meshlet.vertices.size());
        glyphlet.primitiveCount    = static_cast<uint32>(meshlet.triangles.size());

        for (const auto& v : meshlet.vertices)
          vertices.push_back(Vec2{v.x() * scaleFactor, -v.y() * scaleFactor});

        triangles.append_range(meshlet.triangles);
        primitiveTypes.append_range(meshlet.primitiveTypes);
        glyphlets.push_back(std::move(glyphlet));
      }

      if (meshlets.empty())
        glyphlets.push_back(core::GlyphRenderItem{});

      core::GlyphRenderData grd;
      grd.index         = glyphletBase + firstGlyphletIndex;
      grd.glyphletCount = static_cast<uint32>(std::max<size_t>(1, meshlets.size()));

      grd.layout.advanceWidth    = layout.advanceWidth * scaleFactor;
      grd.layout.leftSideBearing = layout.leftSideBearing * scaleFactor;
      grd.layout.glyphCenter     = layout.glyphCenter * scaleFactor;
      if (grd.layout.advanceWidth <= 0.0f)
        grd.layout.advanceWidth = 0.6f; // fall back to a standard advance when the font lacks the metric

      result.glyphsRenderData.emplace(unicode, std::move(grd));
    }

    // .notdef-like stub: stroked box in EM units, drawn for codepoints missing from the font
    {
      constexpr float c_stubWidth  = 0.62f;
      constexpr float c_stubHeight = 0.75f;
      constexpr float c_stubStroke = 0.07f;
      constexpr float c_stubBottom = -0.30f;

      const std::array<Vec2, 4> barOffsets{
          Vec2{0.0f, 0.0f}, // left bar
          Vec2{c_stubWidth - c_stubStroke, 0.0f}, // right bar
          Vec2{0.0f, c_stubHeight - c_stubStroke}, // top bar
          Vec2{0.0f, c_stubBottom}, // bottom bar
      };
      const bool isVertical[4] = {true, true, false, false};

      core::GlyphRenderItem stubGlyphlet;
      stubGlyphlet.vertexBaseIndex   = static_cast<uint32>(vertices.size());
      stubGlyphlet.triangleBaseIndex = static_cast<uint32>(triangles.size());
      stubGlyphlet.vertexCount       = 0;
      stubGlyphlet.primitiveCount    = 0;

      for (uint32 bar = 0; bar < 4; ++bar)
      {
        const Vec2 origin = barOffsets[bar];
        const float width  = isVertical[bar] ? c_stubStroke : c_stubWidth;
        const float height = isVertical[bar] ? c_stubHeight : c_stubStroke;

        const std::array<Vec2, 4> corners{
            Vec2{origin.x(), origin.y()},
            Vec2{origin.x() + width, origin.y()},
            Vec2{origin.x() + width, origin.y() + height},
            Vec2{origin.x(), origin.y() + height},
        };

        const uint32 vertexBase = stubGlyphlet.vertexCount;
        for (const auto& corner : corners)
        {
          vertices.push_back(Vec2{corner.x() * scaleFactor, -corner.y() * scaleFactor});
          ++stubGlyphlet.vertexCount;
        }

        triangles.push_back(Vec3UI{vertexBase, vertexBase + 1, vertexBase + 2});
        triangles.push_back(Vec3UI{vertexBase, vertexBase + 2, vertexBase + 3});
        primitiveTypes.push_back(core::EGlyphPrimitiveType::Solid);
        primitiveTypes.push_back(core::EGlyphPrimitiveType::Solid);
        stubGlyphlet.primitiveCount += 2;
      }

      glyphlets.push_back(std::move(stubGlyphlet));

      result.missingGlyph.index         = glyphletBase + static_cast<uint32>(glyphlets.size()) - 1;
      result.missingGlyph.glyphletCount = 1;
      result.missingGlyph.layout.advanceWidth    = c_stubWidth * scaleFactor;
      result.missingGlyph.layout.leftSideBearing = 0.0f;
      result.missingGlyph.layout.glyphCenter     = Vec2{c_stubWidth * 0.5f * scaleFactor, (c_stubBottom + c_stubHeight) * 0.5f * scaleFactor};
    }

    core::GpuFontData fontData{std::move(vertices), std::move(triangles), std::move(primitiveTypes), std::move(glyphlets)};
    m_gpuResourceManager.allocateFont(std::move(fontData));

    if (const auto atGlyphIt = result.glyphsRenderData.find(U'@'); atGlyphIt != result.glyphsRenderData.end())
      logInfo("Font ", fontName, ": '@' uses ", atGlyphIt->second.glyphletCount, " glyphlet(s), glyphlet base ", glyphletBase);

    m_fontData.emplace(result.name, std::move(result));
  }
}
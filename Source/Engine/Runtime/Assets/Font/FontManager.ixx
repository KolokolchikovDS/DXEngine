module;
#include <oneapi/tbb/scalable_allocator.h>
#include <cassert>
#include <algorithm>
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
      grd.index         = firstGlyphletIndex;
      grd.glyphletCount = static_cast<uint32>(std::max<size_t>(1, meshlets.size()));

      grd.layout.advanceWidth    = layout.advanceWidth * scaleFactor;
      grd.layout.leftSideBearing = layout.leftSideBearing * scaleFactor;
      grd.layout.glyphCenter     = layout.glyphCenter * scaleFactor;

      result.glyphsRenderData.emplace(unicode, std::move(grd));
    }

    core::GpuFontData fontData{std::move(vertices), std::move(triangles), std::move(primitiveTypes), std::move(glyphlets)};
    m_gpuResourceManager.allocateFont(std::move(fontData));

    m_fontData.emplace(result.name, std::move(result));
  }
}
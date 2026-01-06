module;
#include <oneapi/tbb/scalable_allocator.h>
#include "CDT.h"
#include "CDTUtils.h"
module Engine.Runtime.Assets.Font.Builder;

import Engine.Runtime.Assets.Tools.TTFParser;

import Engine.Foundation.TextTypes;
import Engine.Foundation.FileSystem;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import Engine.Foundation.Math;

import <cassert>;
import <ranges>;
import <optional>;

namespace
{
  bool isCharacterAllowed(uint32_t unicode)
  {
    if (unicode >= 32 && unicode <= 126)
      return true;
    return false;
  }

  struct SCurvedTriangle
  {
    Vec2 start;
    Vec2 control;
    Vec2 end;
    bool isConcave = false;
  };

  bool isConcaveCurve(const asset::ttf::Curve& curve)
  {
    const auto dirToEnd     = (curve.end - curve.start).normalize();
    const auto perpToEnd    = dirToEnd.perpendicularProduct();
    const auto dirToControl = (curve.control - curve.start).normalize();
    return perpToEnd.dot(dirToControl) > 0.0f;
  }

  core::SGlyphMeshData buildGlyphMesh(const asset::ttf::Glyph& glyph)
  {
    core::SGlyphMeshData result;
    std::vector<SCurvedTriangle> curvedTriangles;

    std::vector<CDT::V2d<float>> cdtPoints;
    std::vector<CDT::Edge> cdtEdges;

    // Preparing structures before triangulation
    for (const auto& path : glyph.path_list)
    {
      if (path.geometry.empty())
        continue;

      uint32 contourStartIndex = static_cast<uint32>(cdtPoints.size());
      uint32 currentPointIndex = contourStartIndex;

      const auto& firstCurve = path.geometry[0];
      cdtPoints.push_back({firstCurve.start.x(), firstCurve.start.y()});

      auto pushEdge = [&](uint32_t nextIdx)
      {
        cdtEdges.emplace_back(currentPointIndex, nextIdx);
        currentPointIndex = nextIdx;
      };

      for (const auto& curve : path.geometry)
      {
        bool isConcave = false;
        if (curve.is_curve)
        {
          isConcave = isConcaveCurve(curve);
          curvedTriangles.push_back(
              SCurvedTriangle{
                  .start = curve.start,
                  .control = curve.control,
                  .end = curve.end,
                  .isConcave = isConcave
              });
        }

        if (isConcave)
        {
          uint32_t controlIdx = static_cast<uint32>(cdtPoints.size());
          cdtPoints.push_back({curve.control.x(), curve.control.y()});
          pushEdge(controlIdx);

          uint32_t endIdx = static_cast<uint32>(cdtPoints.size());
          cdtPoints.push_back({curve.end.x(), curve.end.y()});
          pushEdge(endIdx);
        }
        else
        {
          uint32_t endIdx = static_cast<uint32>(cdtPoints.size());
          cdtPoints.push_back({curve.end.x(), curve.end.y()});
          pushEdge(endIdx);
        }
      }
      cdtEdges.emplace_back(currentPointIndex, contourStartIndex);
    }

    // Triangulation
    CDT::RemoveDuplicatesAndRemapEdges(cdtPoints, cdtEdges);
    CDT::Triangulation<float> cdt{
        CDT::VertexInsertionOrder::Auto,
        CDT::IntersectingConstraintEdges::TryResolve,
        0};

    cdt.insertVertices(cdtPoints);
    cdt.insertEdges(cdtEdges);
    cdt.eraseOuterTrianglesAndHoles();

    result.vertices.reserve(cdt.vertices.size() + curvedTriangles.size() * 3);
    for (const auto& v : cdt.vertices)
      result.vertices.emplace_back(v.x, v.y);

    result.triangles.reserve(cdt.triangles.size() + curvedTriangles.size());
    for (const auto& t : cdt.triangles)
    {
      result.triangles.emplace_back(t.vertices[0], t.vertices[1], t.vertices[2]);
      result.primitiveTypes.push_back(core::EGlyphPrimitiveType::Solid);
    }

    // add curved triangles
    using IndexOpt   = std::optional<int64>;
    auto indexGetter = [&result](const Vec2& vertex) -> IndexOpt
    {
      const auto it = std::ranges::find_if(result.vertices, [&vertex](const Vec2& v) { return v.isNearEqual(vertex); });
      if (it != std::ranges::end(result.vertices))
        return static_cast<int64>(std::distance(std::ranges::begin(result.vertices), it));
      return std::nullopt;
    };

    auto vertexInserter = [&result](const Vec2& vertex) -> IndexOpt
    {
      result.vertices.push_back(vertex);
      return static_cast<int64>(result.vertices.size() - 1);
    };

    for (const auto& curTri : curvedTriangles)
    {
      const auto startIndex = indexGetter(curTri.start).or_else(
          [&]
          {
            return vertexInserter(curTri.start);
          });

      const auto controlIndex = indexGetter(curTri.control).or_else(
          [&]
          {
            return vertexInserter(curTri.control);
          });

      const auto endIndex = indexGetter(curTri.end).or_else(
          [&]
          {
            return vertexInserter(curTri.end);
          });

      result.triangles.emplace_back(*startIndex, *controlIndex, *endIndex);
      result.primitiveTypes.push_back(curTri.isConcave == true ? core::EGlyphPrimitiveType::Concave : core::EGlyphPrimitiveType::Convex);
    }

    assert(result.triangles.size() == result.primitiveTypes.size());
    return result;
  }
}

core::SFontRawData asset::loadFont(const FString& fontName)
{
  core::SFontRawData res;
  FString fileName     = fontName + ".ttf";
  const auto fontsPath = efs::getDirectoryWithExecutable() / "Resources" / "Fonts";
  const auto path      = fontsPath / fileName;

  ttf::TTFFontData fontData;

  const auto parseResult = ttf::parse_file(path.string().c_str(), &fontData);
  logInfo("Result parsing ttf file ", parseResult);

  FHashFlatMap<uint32, core::SGlyphRawData> glyphsRawData;

  for (const auto& [_, glyph] : fontData.glyphs)
    if (isCharacterAllowed(glyph.character) && glyph.path_list.size() > 0)
    {
      core::SGlyphRawData grd;
      grd.mesh = buildGlyphMesh(glyph);

      core::SGlyphLayoutData gld{};
      gld.advanceWidth    = glyph.advance_width;
      gld.leftSideBearing = glyph.left_side_bearing;
      gld.glyphCenter     = glyph.glyph_center;
      
      grd.layout          = std::move(gld);

      glyphsRawData.emplace(glyph.character, std::move(grd));
    }

  res.name         = fontName;
  res.glyphsRawData = std::move(glyphsRawData);
  res.metaData     = fontData.meta_data;
  return res;
}
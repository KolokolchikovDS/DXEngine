module;
#include "CDT.h"
#include "CDTUtils.h"
module Engine.Runtime.Assets.Glyph.Manager;

import Engine.Foundation.TextTypes;
import Engine.Foundation.FileSystem;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import Engine.Foundation.Math;

import <cassert>;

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

    std::vector<CDT::V2d<float>> cdtPoints;
    std::vector<CDT::Edge> cdtEdges;
    std::vector<SCurvedTriangle> curvedTriangles;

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

    CDT::RemoveDuplicatesAndRemapEdges(cdtPoints, cdtEdges);

    CDT::Triangulation<float> cdt{
        CDT::VertexInsertionOrder::Auto,
        CDT::IntersectingConstraintEdges::TryResolve,
        0};

    cdt.insertVertices(cdtPoints);
    cdt.insertEdges(cdtEdges);
    cdt.eraseOuterTrianglesAndHoles();

    result.vertices.reserve(cdt.vertices.size());
    for (const auto& v : cdt.vertices)
      result.vertices.emplace_back(v.x, v.y);

    result.triangles.reserve(cdt.triangles.size());
    for (const auto& t : cdt.triangles)
      result.triangles.emplace_back(t.vertices[0], t.vertices[1], t.vertices[2]);

    return result;
  }
}

asset::CGlyphManager::CGlyphManager()
{
  const auto fontsPath = efs::getDirectoryWithExecutable() / "Resources" / "Fonts";
  const auto path      = fontsPath / "Roboto-Light.ttf";

  ttf::FontData fontData;

  const auto parseResult = ttf::parse_file(path.string().c_str(), &fontData);
  logInfo("Result parsing ttf file ", parseResult);

  FHashFlatMap<uint32, core::SGlyphMeshData> glyphMeshes;

  for (const auto& [_, glyph] : fontData.glyphs)
    if (isCharacterAllowed(glyph.character) && glyph.path_list.size() > 0)
      glyphMeshes.emplace(glyph.character, buildGlyphMesh(glyph));


  CDT::Triangulation<float> cdt;
}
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
    const auto dirToEnd      = (curve.end - curve.start).normalize();
    const auto parallelToEnd = dirToEnd.parallelProduct();
    const auto dirToControl  = (curve.control - curve.start).normalize();
    if (parallelToEnd.dot(dirToControl) > 0.0f)
      return true;
    return false;
  }

  int32 calculateLastIndex(int32 handledCurves, int32 numCurves, int32 startIndex, int32 indexOffset)
  {
    return handledCurves + 1 == numCurves ? 0 : startIndex + indexOffset;
  }

  void addFirstNewEdges(std::vector<CDT::Edge>& edges, int32& index, int32 numPoints, int32 handledCurves, int32 numCurves)
  {
    if (numPoints == 2)
    {
      const auto lastIndex = calculateLastIndex(handledCurves, numCurves, index, 1);
      edges.emplace_back(index, lastIndex);
      index += 2;
    }
    else if (numPoints == 3)
    {
      edges.emplace_back(index, index + 1);
      const auto lastIndex = calculateLastIndex(handledCurves, numCurves, index, 2);
      edges.emplace_back(index + 1, lastIndex);
      index += 3;
    }
  }
  
  void addNewEdges(std::vector<CDT::Edge>& edges, int32& index, int32 numPoints, int32 handledCurves, int32 numCurves)
  {
    if (index == 0)
      addFirstNewEdges(edges, index, numPoints, handledCurves, numCurves);
    else
    {
      edges.emplace_back(index - 1, index);
      index++;
      if (numPoints == 3)
      {
        const auto lastIndex = calculateLastIndex(handledCurves, numCurves, index, 1);
        edges.emplace_back(index, lastIndex);
      }
    }
  }

  void addNewPoints(std::vector<CDT::V2d<float>>& points, const asset::ttf::Curve& curve, bool isConcaveCurve, int32 currVertexIndexInPath)
  {
    if (currVertexIndexInPath == 0)
    {
      if (isConcaveCurve)
      {
        points.emplace_back(curve.start.x(), curve.start.y());
        points.emplace_back(curve.control.x(), curve.control.y());
        points.emplace_back(curve.end.x(), curve.end.y());
      }
      else
      {
        points.emplace_back(curve.start.x(), curve.start.y());
        points.emplace_back(curve.end.x(), curve.end.y());
      }
    }
    else
    {
      if (isConcaveCurve)
      {
        points.emplace_back(curve.control.x(), curve.control.y());
        points.emplace_back(curve.end.x(), curve.end.y());
      }
      else
      {
        points.emplace_back(curve.end.x(), curve.end.y());
      }
    }
  }

  core::SGlyphMeshData buildGlyphMesh(const asset::ttf::Glyph& glyph)
  {
    core::SGlyphMeshData result;

    std::vector<CDT::V2d<float>> cdtPoints;
    std::vector<CDT::Edge> cdtEdges;
    std::vector<SCurvedTriangle> curvedTriangles;

    int32 glyphIndex = 0;

    for (const auto& path : glyph.path_list)
    {
      int32 currVertexIndexInPath = 0;
      int32 handledCurves         = 0;

      for (const auto& curve : path.geometry)
      {
        if (curve.is_curve)
        {
          if (isConcaveCurve(curve))
          {
            addNewPoints(cdtPoints, curve, true, currVertexIndexInPath);
            addNewEdges(cdtEdges, currVertexIndexInPath, 3, handledCurves, path.geometry.size());
            curvedTriangles.push_back(SCurvedTriangle{.start = curve.start, .control = curve.control, .end = curve.end, .isConcave = true});
          }
          else
          {
            addNewPoints(cdtPoints, curve, false, currVertexIndexInPath);
            addNewEdges(cdtEdges, currVertexIndexInPath, 2, handledCurves, path.geometry.size());
            curvedTriangles.push_back(SCurvedTriangle{.start = curve.start, .control = curve.control, .end = curve.end, .isConcave = false});
          }
        }
        else
        {
          addNewPoints(cdtPoints, curve, false, currVertexIndexInPath);
          addNewEdges(cdtEdges, currVertexIndexInPath, 2, handledCurves, path.geometry.size());
        }

        handledCurves++;
      }
      glyphIndex += currVertexIndexInPath;
    }


    CDT::Triangulation<float> cdt{
        CDT::VertexInsertionOrder::Auto,
        CDT::IntersectingConstraintEdges::TryResolve,
        0};
    CDT::RemoveDuplicatesAndRemapEdges(cdtPoints, cdtEdges);
    cdt.insertVertices(cdtPoints);
    cdt.insertEdges(cdtEdges);
    cdt.eraseOuterTrianglesAndHoles();

    for (const auto& v : cdt.vertices)
    {
      result.vertices.reserve(cdt.vertices.size());
      result.vertices.emplace_back(v.x, v.y);
    }

    for (const auto& t : cdt.triangles)
    {
      result.triangles.reserve(cdt.triangles.size());
      result.triangles.emplace_back(t.vertices[0], t.vertices[1], t.vertices[2]);
    }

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
    if (isCharacterAllowed(glyph.character))
      glyphMeshes.emplace(glyph.character, buildGlyphMesh(glyph));


  CDT::Triangulation<float> cdt;
}
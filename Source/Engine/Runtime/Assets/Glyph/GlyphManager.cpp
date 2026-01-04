module;
#include "CDT.h"
module Engine.Runtime.Assets.Glyph.Manager;

import Engine.Foundation.TextTypes;
import Engine.Foundation.FileSystem;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import Engine.Foundation.Math;

import <cassert>;

namespace
{
  struct SCurvedTriangle
  {
    Vec2 p0;
    Vec2 c;
    Vec2 p1;
    bool isConcave = false;
  };

  bool isConcaveCurve(const asset::ttf::Curve& curve)
  {
    const auto dirToEnd      = (curve.p1 - curve.p0).normalize();
    const auto parallelToEnd = dirToEnd.parallelProduct();
    const auto dirToControl  = (curve.c - curve.p0).normalize();
    if (parallelToEnd.dot(dirToControl) > 0.0f)
      return true;
    return false;
  }

  void addNewEdgesImpl(FVector<CDT::Edge>& edges, int32 startIndex, int32 numNewPoints, int32 handledCurves, int32 numCurves)
  {
    if (numNewPoints == 2)
    {
      const auto lastIndex = handledCurves + 1 == numCurves ? 0 : startIndex + 1;
      edges.emplace_back(startIndex, lastIndex);
    }
    else if (numNewPoints == 3)
    {
      edges.emplace_back(startIndex, startIndex + 1);
      const auto lastIndex = handledCurves + 1 == numCurves ? 0 : startIndex + 2;
      edges.emplace_back(startIndex + 1, lastIndex);
    }
  }


  void addNewEdges(FVector<CDT::Edge>& edges, int32 startIndex, int32 numNewPoints, int32 handledCurves, int32 numCurves)
  {
    if (edges.empty())
      addNewEdgesImpl(edges, startIndex, numNewPoints, handledCurves, numCurves);
    else
    {
      assert(startIndex > 0);
      edges.emplace_back(startIndex - 1, startIndex);
      addNewEdgesImpl(edges, startIndex, numNewPoints, handledCurves, numCurves);
    }
  }

  core::SGlyphMeshData buildGlyphMesh(const asset::ttf::Glyph& glyph)
  {
    core::SGlyphMeshData result;

    FVector<CDT::V2d<float>> cdtPoints;
    FVector<CDT::Edge> cdtEdges;
    FVector<SCurvedTriangle> curvedTriangles;

    int32 glyphIndex = 0;

    for (const auto& path : glyph.path_list)
    {
      int32 currVertexIndexInPath     = 0;
      int32 handledCurves = 0;

      for (const auto& curve : path.geometry)
      {
        if (curve.is_curve)
        {
          if (isConcaveCurve(curve))
          {
            cdtPoints.emplace_back(curve.p0.x(), curve.p0.y());
            cdtPoints.emplace_back(curve.c.x(), curve.c.y());
            cdtPoints.emplace_back(curve.p1.x(), curve.p1.y());

            addNewEdges(cdtEdges, currVertexIndexInPath, 3, handledCurves, path.geometry.size());
            currVertexIndexInPath += 3;

            curvedTriangles.push_back(SCurvedTriangle{.p0 = curve.p0, .c = curve.c, .p1 = curve.p1, .isConcave = true});
          }
          else
          {
            cdtPoints.emplace_back(curve.p0.x(), curve.p0.y());
            cdtPoints.emplace_back(curve.p1.x(), curve.p1.y());

            addNewEdges(cdtEdges, currVertexIndexInPath, 2, handledCurves, path.geometry.size());
            currVertexIndexInPath += 2;

            curvedTriangles.push_back(SCurvedTriangle{.p0 = curve.p0, .c = curve.c, .p1 = curve.p1, .isConcave = false});
          }
        }
        else
        {
          cdtPoints.emplace_back(curve.p0.x(), curve.p0.y());
          cdtPoints.emplace_back(curve.p1.x(), curve.p1.y());

          addNewEdges(cdtEdges, currVertexIndexInPath, 2, handledCurves, path.geometry.size());
          currVertexIndexInPath += 2;
        }

        handledCurves++;
      }
      glyphIndex += currVertexIndexInPath;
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

  for (const auto& [key, glyph] : fontData.glyphs)
  {
    glyphMeshes.emplace(glyph.character, buildGlyphMesh(glyph));
  }


  CDT::Triangulation<float> cdt;
}
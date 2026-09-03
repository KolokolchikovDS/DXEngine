module;
#include <oneapi/tbb/scalable_allocator.h>
#include "CDT.h"
#include "CDTUtils.h"
#include <windows.h>
#include  <cassert>
#include  <filesystem>
#include  <exception>
#include  <ranges>
#include  <optional>
#include  <algorithm>
#include  <array>
#include  <system_error>
module Engine.Runtime.Assets.Font.Builder;

import Engine.Runtime.Assets.Tools.TTFParser;

import Engine.Foundation.TextTypes;
import Engine.Foundation.FileSystem;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import Engine.Foundation.Math;

namespace
{
  constexpr size_t c_meshletMaxVertices  = 128;
  constexpr size_t c_meshletMaxTriangles = 128;

  float isLeft(const Vec2& vertexA, const Vec2& vertexB, const Vec2& vertexC)
  {
    return (vertexB.x() - vertexA.x()) * (vertexC.y() - vertexA.y()) - (vertexB.y() - vertexA.y()) * (vertexC.x() - vertexA.x());
  }

  int getWindingNumber(const Vec2& point, const std::vector<std::vector<Vec2>>& contours)
  {
    int wn = 0;
    for (const auto& poly : contours)
    {
      if (poly.size() < 2)
        continue;

      for (size_t idx = 0; idx < poly.size(); ++idx)
      {
        const Vec2& v1 = poly[idx];
        const Vec2& v2 = poly[(idx + 1) % poly.size()];

        if (v1.y() <= point.y())
        {
          if (v2.y() > point.y())
            if (isLeft(v1, v2, point) > 0)
              ++wn;
        }
        else
        {
          if (v2.y() <= point.y())
            if (isLeft(v1, v2, point) < 0)
              --wn;
        }
      }
    }
    return wn;
  }
  
  bool isNearEqual(const CDT::V2d<float>& p1, const CDT::V2d<float>& p2)
  {
    return std::abs(p1.x - p2.x) < 1e-6 && std::abs(p1.y - p2.y) < 1e-6;
  }

  bool isCharacterAllowed(uint32_t unicode)
  {
    // Surrogates are never mapped by a cmap and cannot appear in valid UTF-32 text
    if (unicode >= 0xD800 && unicode <= 0xDFFF)
      return false;
    return unicode >= 32 && unicode <= 0x10FFFF;
  }

  struct CurvedTriangle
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

  core::GlyphMeshData buildGlyphMesh(const asset::ttf::Glyph& glyph)
  {
    core::GlyphMeshData result;
    std::vector<CurvedTriangle> curvedTriangles;

    std::vector<CDT::V2d<float>> cdtPoints;
    std::vector<CDT::Edge> cdtEdges;
    
    std::vector<std::vector<Vec2>> allContours;
    
    for (const auto& path : glyph.path_list)
    {
      if (path.geometry.empty())
        continue;
      
      std::vector<Vec2> currentWindingPoly;
      const auto& startC = path.geometry[0];
      currentWindingPoly.push_back(startC.start);

      auto pointsIndexGetter = [&](const CDT::V2d<float>& p1) -> std::optional<uint32>
      {
        const auto it = std::ranges::find_if(cdtPoints, [&p1](const CDT::V2d<float>& p2) { return isNearEqual(p1, p2); });
        if (it != std::ranges::end(cdtPoints))
          return static_cast<uint32>(std::distance(std::ranges::begin(cdtPoints), it));
        return std::nullopt;
      };

      auto insertPointAndGetIndex = [&](const CDT::V2d<float>& point) -> std::optional<uint32>
      {
        uint32 controlIdx = static_cast<uint32>(cdtPoints.size());
        cdtPoints.push_back({point.x, point.y});
        return controlIdx;
      };

      // Contour start points can coincide with a point of a neighboring contour; CDT requires unique vertices
      const auto startIdx = pointsIndexGetter({startC.start.x(), startC.start.y()}).or_else(
          [&] { return insertPointAndGetIndex({startC.start.x(), startC.start.y()}); });
      const uint32 contourStartIndex = *startIdx;
      uint32 currentPointIndex       = contourStartIndex;

      auto pushEdge = [&](uint32 nextIdx)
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
              CurvedTriangle{
                  .start = curve.start,
                  .control = curve.control,
                  .end = curve.end,
                  .isConcave = isConcave
              });
        }

        if (isConcave)
        {
          auto controlIdx = pointsIndexGetter({curve.control.x(), curve.control.y()}).or_else(
              [&] { return insertPointAndGetIndex({curve.control.x(), curve.control.y()}); });
          pushEdge(*controlIdx);

          auto endIdx = pointsIndexGetter({curve.end.x(), curve.end.y()}).or_else(
              [&] { return insertPointAndGetIndex({curve.end.x(), curve.end.y()}); });
          pushEdge(*endIdx);
          
          currentWindingPoly.push_back(curve.control);
          currentWindingPoly.push_back(curve.end);
        }
        else
        {
          auto endIdx = pointsIndexGetter({curve.end.x(), curve.end.y()}).or_else(
              [&] { return insertPointAndGetIndex({curve.end.x(), curve.end.y()}); });
          pushEdge(*endIdx);
          
          currentWindingPoly.push_back(curve.end);
        }
      }
      cdtEdges.emplace_back(currentPointIndex, contourStartIndex);
      
      if (!currentWindingPoly.empty()) {
          allContours.push_back(std::move(currentWindingPoly));
      }
    }

    // Triangulation
    CDT::Triangulation<float> cdt{
        CDT::VertexInsertionOrder::Auto,
        CDT::IntersectingConstraintEdges::TryResolve,
        0};

    cdt.insertVertices(cdtPoints);
    cdt.insertEdges(cdtEdges);
    cdt.eraseOuterTriangles(); 
    
    result.vertices.reserve(cdt.vertices.size() + curvedTriangles.size() * 3);
    for (const auto& v : cdt.vertices)
      result.vertices.emplace_back(v.x, v.y);

    result.triangles.reserve(cdt.triangles.size() + curvedTriangles.size());
    for (const auto& t : cdt.triangles)
    {
      Vec2 p0 = result.vertices[t.vertices[0]];
      Vec2 p1 = result.vertices[t.vertices[1]];
      Vec2 p2 = result.vertices[t.vertices[2]];

      // Keep the triangle if any of its vertices lies inside a contour: the center test drops thin
      // boundary triangles of complex outlines (e.g. calligraphic strokes), producing holes
      const int wn0 = getWindingNumber(p0, allContours);
      const int wn1 = getWindingNumber(p1, allContours);
      const int wn2 = getWindingNumber(p2, allContours);
      if (wn0 == 0 && wn1 == 0 && wn2 == 0)
        continue;

      result.triangles.emplace_back(t.vertices[0], t.vertices[1], t.vertices[2]);
      result.primitiveTypes.push_back(core::EGlyphPrimitiveType::Solid);
    }

    // add curved triangles
    using IndexOpt   = std::optional<uint32>;
    auto indexGetter = [&result](const Vec2& vertex) -> IndexOpt
    {
      const auto it = std::ranges::find_if(result.vertices, [&vertex](const Vec2 &v) { return v.isNearEqual(vertex); });
      if (it != std::ranges::end(result.vertices))
        return static_cast<uint32>(std::distance(std::ranges::begin(result.vertices), it));
      return std::nullopt;
    };

    auto vertexInserter = [&result](const Vec2 &vertex) -> IndexOpt
    {
      result.vertices.push_back(vertex);
      return static_cast<uint32>(result.vertices.size() - 1);
    };

    for (const auto& curTri : curvedTriangles)
    {
      const auto startIndex = indexGetter(curTri.start).or_else(
          [&] { return vertexInserter(curTri.start); });

      const auto controlIndex = indexGetter(curTri.control).or_else(
          [&] { return vertexInserter(curTri.control); });

      const auto endIndex = indexGetter(curTri.end).or_else(
          [&] { return vertexInserter(curTri.end); });

      result.triangles.emplace_back(*startIndex, *controlIndex, *endIndex);
      result.primitiveTypes.push_back(curTri.isConcave == true ? core::EGlyphPrimitiveType::Concave : core::EGlyphPrimitiveType::Convex);
    }

    assert(result.triangles.size() == result.primitiveTypes.size());
    return result;
  }

  bool appendMeshletTriangle(
      core::GlyphMeshData& meshlet,
      FHashFlatMap<uint32, uint32>& globalToLocal,
      const core::GlyphMeshData& source,
      const Vec3UI& triangle,
      core::EGlyphPrimitiveType primitiveType)
  {
    std::array<uint32, 3> localIndices;
    const std::array<uint32, 3> globalIndices{triangle.x(), triangle.y(), triangle.z()};
    uint32 newVertexCount = 0;
    for (uint32 corner = 0; corner < 3; ++corner)
    {
      const uint32 globalIndex = globalIndices[corner];
      if (const auto it = globalToLocal.find(globalIndex); it != globalToLocal.end())
        localIndices[corner] = it->second;
      else
        localIndices[corner] = static_cast<uint32>(meshlet.vertices.size()) + newVertexCount++;
    }

    if (meshlet.triangles.size() + 1 > c_meshletMaxTriangles || meshlet.vertices.size() + newVertexCount > c_meshletMaxVertices)
      return false;

    for (uint32 corner = 0; corner < 3; ++corner)
    {
      const uint32 globalIndex = globalIndices[corner];
      if (!globalToLocal.contains(globalIndex))
      {
        globalToLocal.emplace(globalIndex, localIndices[corner]);
        meshlet.vertices.push_back(source.vertices[globalIndex]);
      }
    }

    meshlet.triangles.emplace_back(localIndices[0], localIndices[1], localIndices[2]);
    meshlet.primitiveTypes.push_back(primitiveType);
    return true;
  }

  FVector<core::GlyphMeshData> buildGlyphMeshlets(const core::GlyphMeshData& glyphMesh)
  {
    assert(glyphMesh.triangles.size() == glyphMesh.primitiveTypes.size());

    FVector<core::GlyphMeshData> meshlets;
    core::GlyphMeshData current;
    FHashFlatMap<uint32, uint32> globalToLocal;

    for (size_t triIndex = 0; triIndex < glyphMesh.triangles.size(); ++triIndex)
    {
      const auto& triangle      = glyphMesh.triangles[triIndex];
      const auto primitiveType  = glyphMesh.primitiveTypes[triIndex];

      if (!appendMeshletTriangle(current, globalToLocal, glyphMesh, triangle, primitiveType))
      {
        meshlets.push_back(std::move(current));
        current        = {};
        globalToLocal.clear();
        // A single triangle always fits into an empty meshlet
        appendMeshletTriangle(current, globalToLocal, glyphMesh, triangle, primitiveType);
      }
    }

    if (!current.triangles.empty())
      meshlets.push_back(std::move(current));

    return meshlets;
  }
}

core::FontRawData asset::loadFontImpl(const FString& fontName)
{
  core::FontRawData res;
  FString fileName     = fontName + ".ttf";
  const auto fontsPath = core::getDirectoryWithExecutable() / "Resources" / "Fonts";
  auto path            = fontsPath / fileName;

  if (!core::exists(path))
  {
    wchar_t windowsDir[MAX_PATH]{};
    const auto dirSize = GetEnvironmentVariableW(L"WINDIR", windowsDir, static_cast<DWORD>(std::size(windowsDir)));
    if (dirSize > 0 && dirSize < std::size(windowsDir))
      path = std::filesystem::path{windowsDir} / "Fonts" / fileName.c_str();

    if (!core::exists(path))
    {
      logError("Font file not found: ", fileName.c_str(), " in Resources/Fonts or Windows fonts directory");
      return res;
    }
  }

  ttf::TTFFontData fontData;

  const auto parseResult = ttf::parse_file(path.string().c_str(), &fontData);
  logInfo("Result parsing ttf file ", parseResult, " (", fileName.c_str(), ")");

FHashFlatMap<uint32, core::GlyphRawData> glyphsRawData;

  size_t totalMeshlets      = 0;
  size_t totalVertices      = 0;
  size_t totalTriangles     = 0;
  size_t glyphsWithoutTriangles = 0;
  size_t skippedGlyphs      = 0;
  size_t maxMeshletsPerGlyph = 0;

  for (const auto& [_, glyph] : fontData.glyphs)
  {
    if (isCharacterAllowed(glyph.character) && glyph.path_list.size() > 0)
    {
      core::GlyphRawData grd;
      try
      {
        grd.meshlets = buildGlyphMeshlets(buildGlyphMesh(glyph));
      }
      catch (const std::exception& e)
      {
        logError("Failed to build glyph U+", glyph.character, ": ", e.what());
        ++skippedGlyphs;
        continue;
      }

      bool glyphHasTriangles = false;
      for (const auto& meshlet : grd.meshlets)
      {
        ++totalMeshlets;
        totalVertices += meshlet.vertices.size();
        totalTriangles += meshlet.triangles.size();
        glyphHasTriangles |= !meshlet.triangles.empty();
      }
      if (grd.meshlets.size() > maxMeshletsPerGlyph)
        maxMeshletsPerGlyph = grd.meshlets.size();
      if (!glyphHasTriangles)
        ++glyphsWithoutTriangles;

      core::GlyphLayoutData gld{};
      gld.advanceWidth    = glyph.advance_width;
      gld.leftSideBearing = glyph.left_side_bearing;
      gld.glyphCenter     = glyph.glyph_center;

      grd.layout = std::move(gld);

      glyphsRawData.emplace(glyph.character, std::move(grd));
    }
  }

  res.name          = fontName;
  res.glyphsRawData = std::move(glyphsRawData);
  res.metaData      = fontData.meta_data;
  res.kerningTable  = std::move(fontData.kerning_table);

  logInfo("Font ", fontName, ": ", res.glyphsRawData.size(), " glyphs built, ", skippedGlyphs, " skipped, ",
          totalMeshlets, " meshlets, ", totalVertices, " vertices, ", totalTriangles, " triangles, ",
          glyphsWithoutTriangles, " glyphs without triangles, max meshlets per glyph ", maxMeshletsPerGlyph);
  return res;
}

FVector<FString> asset::getFontFileNames()
{
  FVector<FString> result;

  const auto fontsPath = core::getDirectoryWithExecutable() / "Resources" / "Fonts";
  std::error_code errorCode;
  for (auto it = std::filesystem::directory_iterator{fontsPath, errorCode};
       it != std::filesystem::directory_iterator{};
       it.increment(errorCode))
  {
    if (errorCode)
      break;
    if (it->is_regular_file() && it->path().extension() == ".ttf")
      result.push_back(FString{it->path().stem().string()});
  }

  return result;
}
module;
#include <array>
export module Engine.Runtime.Assets.MeshletPack;

import Engine.Foundation.CoreTypes;

namespace asset
{
  export template <typename TVertex, typename TTriangle, typename TPrimitive, size_t MaxVertices, size_t MaxTriangles>
  class CMeshletPack
  {
  public:
    FVector<TVertex> vertices;
    FVector<TTriangle> triangles;
    FVector<TPrimitive> primitives;

    bool canAppend(size_t newVertexCount) const noexcept
    {
      return triangles.size() + 1 <= MaxTriangles && vertices.size() + newVertexCount <= MaxVertices;
    }
  };

  // Packs triangles into bounded meshlets, deduplicating vertices within each meshlet.
  // Returns the list of filled meshlets; the input triangle/primitive order is preserved.
  export template <typename TVertex, typename TTriangle, typename TPrimitive, size_t MaxVertices, size_t MaxTriangles>
  FVector<CMeshletPack<TVertex, TTriangle, TPrimitive, MaxVertices, MaxTriangles>> packMeshlets(
      const FVector<TVertex>& sourceVertices,
      const FVector<TTriangle>& sourceTriangles,
      const FVector<TPrimitive>& sourcePrimitives)
  {
    using PackType = CMeshletPack<TVertex, TTriangle, TPrimitive, MaxVertices, MaxTriangles>;

    FVector<PackType> result;
    PackType current;
    FHashFlatMap<size_t, uint32> globalToLocal;

    const auto appendTriangle = [&](const TTriangle& triangle, TPrimitive primitive)
    {
      std::array<uint32, 3> localIndices;
      const std::array<size_t, 3> globalIndices{triangle.x(), triangle.y(), triangle.z()};
      uint32 newVertexCount = 0;
      for (uint32 corner = 0; corner < 3; ++corner)
      {
        const size_t globalIndex = globalIndices[corner];
        if (const auto it = globalToLocal.find(globalIndex); it != globalToLocal.end())
          localIndices[corner] = it->second;
        else
          localIndices[corner] = static_cast<uint32>(current.vertices.size()) + newVertexCount++;
      }

      if (!current.canAppend(newVertexCount))
        return false;

      for (uint32 corner = 0; corner < 3; ++corner)
      {
        const size_t globalIndex = globalIndices[corner];
        if (!globalToLocal.contains(globalIndex))
        {
          globalToLocal.emplace(globalIndex, localIndices[corner]);
          current.vertices.push_back(sourceVertices[globalIndex]);
        }
      }

      current.triangles.emplace_back(localIndices[0], localIndices[1], localIndices[2]);
      current.primitives.push_back(primitive);
      return true;
    };

    for (size_t idx = 0; idx < sourceTriangles.size(); ++idx)
    {
      const auto& triangle     = sourceTriangles[idx];
      const auto primitive     = sourcePrimitives[idx];

      if (!appendTriangle(triangle, primitive))
      {
        result.push_back(std::move(current));
        current        = {};
        globalToLocal.clear();
        // A single triangle always fits into an empty meshlet
        appendTriangle(triangle, primitive);
      }
    }

    if (!current.triangles.empty())
      result.push_back(std::move(current));

    return result;
  }
}
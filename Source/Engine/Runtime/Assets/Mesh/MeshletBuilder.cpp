module;
#include <meshoptimizer.h>
module Engine.Runtime.Assets.MeshletBuilder;

import <algorithm>;

namespace
{
  constexpr size_t c_maxVertices  = 64;
  constexpr size_t c_maxTriangles = 124;
  constexpr float c_coneWeight    = 0.0f;
  constexpr size_t c_lodCount     = 7;
  constexpr float c_lodThreshold  = 0.6f;
  constexpr float c_targetError = 0.15f;


  void processMeshlets(
      const FVector<uint32>& indices,
      const FVector<core::SVertex>& vertices,
      float lodError,
      core::SMeshletGeometry& result)
  {
    size_t maxMeshlets = meshopt_buildMeshletsBound(indices.size(), c_maxVertices, c_maxTriangles);
    FVector<meshopt_Meshlet> localMeshlets(maxMeshlets);
    FVector<uint32> localMeshletVertices(indices.size());
    FVector<uint8> localMeshletTriangles(indices.size());

    size_t meshletCount = meshopt_buildMeshlets(
        localMeshlets.data(),
        localMeshletVertices.data(),
        localMeshletTriangles.data(),
        indices.data(),
        indices.size(),
        &vertices.data()->pos.m_data[0],
        vertices.size(),
        sizeof(core::SVertex),
        c_maxVertices,
        c_maxTriangles,
        c_coneWeight);

    const meshopt_Meshlet& last = localMeshlets[meshletCount - 1];
    localMeshlets.resize(meshletCount);


    core::SMeshLOD lodInfo;
    lodInfo.meshletOffset = static_cast<uint32>(result.meshlets.size());
    lodInfo.meshletCount  = static_cast<uint32>(meshletCount);
    lodInfo.error         = lodError;
    result.lods.push_back(lodInfo);


    for (auto& m : localMeshlets)
    {
      meshopt_optimizeMeshlet(
          &localMeshletVertices[m.vertex_offset],
          &localMeshletTriangles[m.triangle_offset],
          m.triangle_count,
          m.vertex_count);

      auto bounds = meshopt_computeMeshletBounds(
          &localMeshletVertices[m.vertex_offset],
          &localMeshletTriangles[m.triangle_offset],
          m.triangle_count,
          &vertices.data()->pos.m_data[0],
          vertices.size(),
          sizeof(core::SVertex));

      core::SBoundingSphere bound{.sphere = Vec4{bounds.center[0], bounds.center[1], bounds.center[2], bounds.radius}};
      result.meshletBounds.push_back(std::move(bound));

      uint32 globalTriangleOffset = static_cast<uint32>(result.meshletTriangles.size());

      for (uint32 i = 0; i < m.triangle_count; ++i)
      {
        uint32 i0 = 3 * i + 0 + m.triangle_offset;
        uint32 i1 = 3 * i + 1 + m.triangle_offset;
        uint32 i2 = 3 * i + 2 + m.triangle_offset;

        uint8 vIdx0 = localMeshletTriangles[i0];
        uint8 vIdx1 = localMeshletTriangles[i1];
        uint8 vIdx2 = localMeshletTriangles[i2];

        uint32 packed = ((static_cast<uint32>(vIdx0) & 0xFF) << 0) |
                        ((static_cast<uint32>(vIdx1) & 0xFF) << 8) |
                        ((static_cast<uint32>(vIdx2) & 0xFF) << 16);
        result.meshletTriangles.push_back(packed);
      }

      uint32 globalVertexOffset = static_cast<uint32>(result.meshletVertices.size());
      for (uint32 i = 0; i < m.vertex_count; ++i)
      {
        result.meshletVertices.push_back(localMeshletVertices[m.vertex_offset + i]);
      }

      core::SMeshlet em;
      em.triangleCount  = m.triangle_count;
      em.triangleOffset = globalTriangleOffset;
      em.vertexCount    = m.vertex_count;
      em.vertexOffset   = globalVertexOffset;
      result.meshlets.push_back(em);
    }
  }
}

core::SMeshletGeometry asset::buildMeshlets(core::SMeshRawData& mesh)
{
  // Mesh Optimization 
  FVector<uint32> remap(mesh.vertices.size());
  size_t uniqueVertices = meshopt_generateVertexRemap(
      remap.data(),
      mesh.indices.data(),
      mesh.indices.size(),
      mesh.vertices.data(),
      mesh.vertices.size(),
      sizeof(core::SVertex));

  meshopt_remapVertexBuffer(mesh.vertices.data(), mesh.vertices.data(), mesh.vertices.size(), sizeof(core::SVertex), remap.data());
  meshopt_remapIndexBuffer(mesh.indices.data(), mesh.indices.data(), mesh.indices.size(), remap.data());
  mesh.vertices.resize(uniqueVertices);

  meshopt_optimizeVertexCache(mesh.indices.data(), mesh.indices.data(), mesh.indices.size(), mesh.vertices.size());
  meshopt_optimizeVertexFetch(
      mesh.vertices.data(),
      mesh.indices.data(),
      mesh.indices.size(),
      mesh.vertices.data(),
      mesh.vertices.size(),
      sizeof(core::SVertex));

  core::SMeshletGeometry result;
  result.vertices = std::move(mesh.vertices);

  // Calculate mesh bounds
  Vec3 center;
  for (auto& v : result.vertices)
    center += v.pos;

  center /= float(result.vertices.size());

  float radius = 0;
  for (auto& v : result.vertices)
    radius = std::max(radius, center.distance(v.pos));

  result.meshBounds.sphere = Vec4{center.x(), center.y(), center.z(), radius};


  // Build LOD and meshlets
  FVector<uint32> currentIndices = mesh.indices;
  float currentError             = 0.0f;

  for (size_t i = 0; i < c_lodCount; ++i)
  {
    processMeshlets(currentIndices, result.vertices, currentError, result);

    if (i == c_lodCount - 1)
      break;

    size_t nextIndicesTarget = size_t(double(currentIndices.size()) * c_lodThreshold);

    if (nextIndicesTarget < 126)
      nextIndicesTarget = 0;

    if (nextIndicesTarget == 0)
      break;

    FVector<uint32> nextIndices(currentIndices.size());
    float simplificationError = 0.f;

    size_t nextIndexCount = meshopt_simplify(
        nextIndices.data(),
        currentIndices.data(),
        currentIndices.size(),
        &result.vertices.data()->pos.m_data[0],
        result.vertices.size(),
        sizeof(core::SVertex),
        nextIndicesTarget,
        c_targetError,
        0,
        &simplificationError
        );

    if (nextIndexCount == currentIndices.size() || nextIndexCount == 0)
      break;

    nextIndices.resize(nextIndexCount);

    meshopt_optimizeVertexCache(nextIndices.data(), nextIndices.data(), nextIndices.size(), result.vertices.size());

    currentIndices = std::move(nextIndices);
    currentError   = simplificationError;
  }

  return result;
}
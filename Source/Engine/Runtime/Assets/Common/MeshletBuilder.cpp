module;
#include <meshoptimizer.h>
#include <Shared/SharedRenderTypes.h>
#include <Shared/SharedConstants.h>
#include <algorithm>
#include <limits>
#include <optional>
#include <cmath>
#include <utility>
#pragma warning(push, 0)
#include <oneapi/tbb/blocked_range.h>
#include <oneapi/tbb/parallel_for.h>
#pragma warning(pop)
module Engine.Runtime.Assets.MeshletBuilder;

import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;


namespace
{
  
  struct SimplifyResult
  {
    FVector<uint32> indices;
    float error = 0.0f;
  };


  std::optional<SimplifyResult> simplifyLod(
      const FVector<uint32>& currentIndices,
      const FVector<Vec3>& positions,
      const FVector<Vec3>& normals,
      size_t targetIndexCount,
      float targetError)
  {
    FVector<uint32> nextIndices(currentIndices.size());
    float simplificationError = 0.f;
    size_t nextIndexCount     = 0;

    const size_t currentCount = currentIndices.size();
    const auto threshold      = static_cast<size_t>(
      static_cast<float>(currentCount) * MESHLET_INSUFFICIENT_REDUCTION_THRESHOLD);

    // Strategy 1: with attributes (normals)
    {
      const float normalWeights[3] = {1.f, 1.f, 1.f};
      nextIndexCount               = meshopt_simplifyWithAttributes(
          nextIndices.data(),
          currentIndices.data(),
          currentCount,
          &positions.data()->m_data[0],
          positions.size(),
          sizeof(Vec3),
          &normals.data()->m_data[0],
          sizeof(Vec3),
          normalWeights,
          3,
          nullptr,
          targetIndexCount,
          targetError,
          meshopt_SimplifySparse,
          &simplificationError);
    }

    // Strategy 2: with attributes (normals) smaller weights
    if (nextIndexCount > threshold)
    {
      const float normalWeights[3] = {0.5f, 0.5f, 0.5f};
      nextIndexCount               = meshopt_simplifyWithAttributes(
          nextIndices.data(),
          currentIndices.data(),
          currentCount,
          &positions.data()->m_data[0],
          positions.size(),
          sizeof(Vec3),
          &normals.data()->m_data[0],
          sizeof(Vec3),
          normalWeights,
          3,
          nullptr,
          targetIndexCount,
          targetError,
          meshopt_SimplifySparse,
          &simplificationError);
    }

    // Strategy 3: without attributes, Sparse
    if (nextIndexCount > threshold)
    {
      nextIndexCount = meshopt_simplify(
          nextIndices.data(),
          currentIndices.data(),
          currentCount,
          &positions.data()->m_data[0],
          positions.size(),
          sizeof(Vec3),
          targetIndexCount,
          targetError,
          meshopt_SimplifySparse,
          &simplificationError);
    }

    // Strategy 4: Regularize
    if (nextIndexCount > threshold)
    {
      nextIndexCount = meshopt_simplify(
          nextIndices.data(),
          currentIndices.data(),
          currentCount,
          &positions.data()->m_data[0],
          positions.size(),
          sizeof(Vec3),
          targetIndexCount,
          targetError,
          meshopt_SimplifyRegularize,
          &simplificationError);
    }

    // Strategy 5: Regularize with increased error
    if (nextIndexCount > threshold)
    {
      nextIndexCount = meshopt_simplify(
          nextIndices.data(),
          currentIndices.data(),
          currentCount,
          &positions.data()->m_data[0],
          positions.size(),
          sizeof(Vec3),
          targetIndexCount,
          targetError * MESHLET_PERMISSIVE_ERROR_MULTIPLIER,
          meshopt_SimplifyRegularize,
          &simplificationError);
    }

    // Strategy 6: Permissive with increased error
    if (nextIndexCount > threshold)
    {
      nextIndexCount = meshopt_simplify(
          nextIndices.data(),
          currentIndices.data(),
          currentCount,
          &positions.data()->m_data[0],
          positions.size(),
          sizeof(Vec3),
          targetIndexCount,
          targetError * MESHLET_INCREASED_ERROR_MULTIPLIER,
          meshopt_SimplifyPermissive,
          &simplificationError);
    }

    // Strategy 7: Very aggressive
    if (nextIndexCount > threshold)
    {
      nextIndexCount = meshopt_simplify(
          nextIndices.data(),
          currentIndices.data(),
          currentCount,
          &positions.data()->m_data[0],
          positions.size(),
          sizeof(Vec3),
          targetIndexCount,
          targetError * MESHLET_AGGRESSIVE_ERROR_MULTIPLIER,
          meshopt_SimplifyPermissive,
          &simplificationError);
    }

    // Strategy 8: Last resort — target 0, unlimited error
    if (nextIndexCount > threshold)
    {
      nextIndexCount = meshopt_simplify(
          nextIndices.data(),
          currentIndices.data(),
          currentCount,
          &positions.data()->m_data[0],
          positions.size(),
          sizeof(Vec3),
          targetIndexCount,
          1e6f,
          meshopt_SimplifyPermissive,
          &simplificationError);
    }

    if (nextIndexCount == 0 || nextIndexCount >= currentCount)
      return std::nullopt;

    nextIndices.resize(nextIndexCount);
    return SimplifyResult{std::move(nextIndices), simplificationError};
  }

  void processMeshlets(
    const FVector<uint32>& indices,
    const FVector<Vec3>& positions,
    const FVector<core::RawMeshData::VertexType>& sourceVertices,
    float lodError,
    float lodScale,
    core::MeshletGeometry& result)
  {
    if (indices.empty() || positions.empty())
      return;

    size_t maxMeshlets = meshopt_buildMeshletsBound(indices.size(), MAX_MESHLET_VERTEXES, MAX_MESHLET_TRIANGLES);
    FVector<meshopt_Meshlet> localMeshlets(maxMeshlets);
    FVector<uint32> localMeshletVertices(maxMeshlets * MAX_MESHLET_VERTEXES);
    FVector<uint8> localMeshletTriangles(maxMeshlets * MAX_MESHLET_TRIANGLES * 3);

    size_t meshletCount = meshopt_buildMeshlets(
        localMeshlets.data(),
        localMeshletVertices.data(),
        localMeshletTriangles.data(),
        indices.data(),
        indices.size(),
        &positions.data()->m_data[0],
        positions.size(),
        sizeof(Vec3),
        MAX_MESHLET_VERTEXES,
        MAX_MESHLET_TRIANGLES,
        MESHLET_CONE_WEIGHT);

    localMeshlets.resize(meshletCount);

    MeshLod lodInfo{};
    lodInfo.meshletOffset = static_cast<uint32>(result.meshlets.size());
    lodInfo.meshletCount  = static_cast<uint32>(meshletCount);
    lodInfo.error         = lodError * lodScale;
    // Паддинг тоже инициализируется: он уезжает и в GPU-буфер, и в закешированный контейнер, а
    // неинициализированные байты делают результат кухни невоспроизводимым.
    lodInfo.padding = 0.0f;
    result.lods.push_back(lodInfo);

    for (auto& meshlet : localMeshlets)
    {
      meshopt_optimizeMeshlet(
          &localMeshletVertices[meshlet.vertex_offset],
          &localMeshletTriangles[meshlet.triangle_offset],
          meshlet.triangle_count,
          meshlet.vertex_count);

      auto bounds = meshopt_computeMeshletBounds(
          &localMeshletVertices[meshlet.vertex_offset],
          &localMeshletTriangles[meshlet.triangle_offset],
          meshlet.triangle_count,
          &positions.data()->m_data[0],
          positions.size(),
          sizeof(Vec3));

      MeshletBounds meshletBounds;
      meshletBounds.sphere     = {bounds.center[0], bounds.center[1], bounds.center[2], bounds.radius};

      Vec3 boxMin{std::numeric_limits<float>::max(), std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
      Vec3 boxMax{std::numeric_limits<float>::lowest(), std::numeric_limits<float>::lowest(), std::numeric_limits<float>::lowest()};
      for (uint32 idx = 0; idx < meshlet.vertex_count; ++idx)
      {
        const auto& vertexPos = positions[localMeshletVertices[meshlet.vertex_offset + idx]];
        boxMin = Vec3{std::min(boxMin.x(), vertexPos.x()), std::min(boxMin.y(), vertexPos.y()), std::min(boxMin.z(), vertexPos.z())};
        boxMax = Vec3{std::max(boxMax.x(), vertexPos.x()), std::max(boxMax.y(), vertexPos.y()), std::max(boxMax.z(), vertexPos.z())};
      }
      meshletBounds.aabbMin  = {boxMin.x(), boxMin.y(), boxMin.z()};
      meshletBounds.padding0 = 0.0f;
      meshletBounds.aabbMax  = {boxMax.x(), boxMax.y(), boxMax.z()};
      meshletBounds.padding1 = 0.0f;
      result.meshletBounds.push_back(meshletBounds);

      uint32 globalTriangleOffset = static_cast<uint32>(result.meshletTriangleIndices.size());

      for (uint32 idx = 0; idx < meshlet.triangle_count; ++idx)
      {
        uint32 base = meshlet.triangle_offset + 3 * idx;
        uint8 vIdx0 = localMeshletTriangles[base + 0];
        uint8 vIdx1 = localMeshletTriangles[base + 1];
        uint8 vIdx2 = localMeshletTriangles[base + 2];

        uint32 packed = (static_cast<uint32>(vIdx0) << 0) |
                        (static_cast<uint32>(vIdx1) << 8) |
                        (static_cast<uint32>(vIdx2) << 16);
        result.meshletTriangleIndices.push_back(packed);
      }

      uint32 globalVertexOffset = static_cast<uint32>(result.vertexPos.size());

      for (uint32 idx = 0; idx < meshlet.vertex_count; ++idx)
      {
        uint32 sourceVertexIndex = localMeshletVertices[meshlet.vertex_offset + idx];
        const auto& sourceVertex = sourceVertices[sourceVertexIndex];

        VertexPosition vertexPos{};
        vertexPos.x    = sourceVertex.x;
        vertexPos.y    = sourceVertex.y;
        vertexPos.z    = sourceVertex.z;
        vertexPos.padd = 0;
        result.vertexPos.push_back(vertexPos);

        VertexAttribute vertexAttr;
        vertexAttr.normal  = sourceVertex.normal;
        vertexAttr.tu      = sourceVertex.tu;
        vertexAttr.tv      = sourceVertex.tv;
        vertexAttr.tangent = sourceVertex.tangent;
        vertexAttr.padd    = 0;
        vertexAttr.tu1     = sourceVertex.tu1;
        vertexAttr.tv1     = sourceVertex.tv1;
        vertexAttr.padding = 0.0f;
        result.vertexAttrs.push_back(vertexAttr);
      }

      Meshlet em;
      em.triangleCount  = meshlet.triangle_count;
      em.triangleOffset = globalTriangleOffset;
      em.vertexCount    = meshlet.vertex_count;
      em.vertexOffset   = globalVertexOffset;
      result.meshlets.push_back(em);
    }
  }

}


core::MeshletGeometry asset::buildMeshlets(core::RawMeshData& mesh)
{
  // Mesh Optimization
  constexpr auto vertexSize = sizeof(core::RawMeshData::VertexType);
  FVector<uint32> remap(mesh.vertices.size());
  size_t uniqueVertices = meshopt_generateVertexRemap(
      remap.data(),
      mesh.indices.data(),
      mesh.indices.size(),
      mesh.vertices.data(),
      mesh.vertices.size(),
      vertexSize);

  meshopt_remapVertexBuffer(mesh.vertices.data(), mesh.vertices.data(), mesh.vertices.size(), vertexSize, remap.data());
  meshopt_remapIndexBuffer(mesh.indices.data(), mesh.indices.data(), mesh.indices.size(), remap.data());
  mesh.vertices.resize(uniqueVertices);

  meshopt_optimizeVertexCache(mesh.indices.data(), mesh.indices.data(), mesh.indices.size(), mesh.vertices.size());
  meshopt_optimizeVertexFetch(
      mesh.vertices.data(),
      mesh.indices.data(),
      mesh.indices.size(),
      mesh.vertices.data(),
      mesh.vertices.size(),
      vertexSize);
  
  core::MeshletGeometry result;
  result.vertexPos.reserve(mesh.vertices.size());
  result.vertexAttrs.reserve(mesh.vertices.size());

  // Dequantize positions 
  FVector<Vec3> positions(mesh.vertices.size());
  for (size_t idx = 0; idx < mesh.vertices.size(); ++idx)
  {
    const auto& vertex = mesh.vertices[idx];
    positions[idx]  = Vec3(
        meshopt_dequantizeHalf(vertex.x),
        meshopt_dequantizeHalf(vertex.y),
        meshopt_dequantizeHalf(vertex.z));
  }

  // Dequantize normals
  FVector<Vec3> normals(mesh.vertices.size());
  for (size_t idx = 0; idx < mesh.vertices.size(); ++idx)
  {
    const auto& vertex = mesh.vertices[idx];
    normals[idx]    = Vec3(
        static_cast<float>(vertex.normal & 1023) / 511.f - 1.f,
        static_cast<float>((vertex.normal >> 10) & 1023) / 511.f - 1.f,
        static_cast<float>((vertex.normal >> 20) & 1023) / 511.f - 1.f);
  }

  //  Compute mesh bounds 
  result.meshBounds = core::boundsFromPoints(positions);

  // Build LODs and meshlets
  constexpr size_t minTrianglesForLastLod = MIN_MESHLET_TRIANGLES * MESHLET_TARGET_MESHLETS_AT_LAST;

  FVector<uint32> currentIndices = mesh.indices;
  float currentError             = 0.0f;
  float lodScale                 = meshopt_simplifyScale(
      &positions.data()->m_data[0],
      positions.size(),
      sizeof(Vec3));

  size_t prevMeshletCount          = std::numeric_limits<size_t>::max();
  size_t stagnationCount           = 0;
  constexpr size_t c_maxStagnation = 1;

  for (size_t lodIndex = 0; lodIndex < MESHLET_MAX_LOD_COUNT; ++lodIndex)
  {
    processMeshlets(currentIndices, positions, mesh.vertices, currentError, lodScale, result);

    const auto& lastLod = result.lods.back();

    if (lastLod.meshletCount <= MESHLET_TARGET_MESHLETS_AT_LAST)
      break;

    if (lastLod.meshletCount >= prevMeshletCount)
    {
      ++stagnationCount;
      if (stagnationCount >= c_maxStagnation)
        break;
    }
    else
      stagnationCount = 0;

    prevMeshletCount = lastLod.meshletCount;

    size_t currentTriCount = currentIndices.size() / 3;
    if (currentTriCount <= minTrianglesForLastLod)
      break;

    float adaptiveRatio = MESHLET_SIMPLIFY_RATIO;
    if (lodIndex >= 3)
      adaptiveRatio = MESHLET_ADAPTIVE_RATIO_MID;
    if (lodIndex >= 6)
      adaptiveRatio = MESHLET_ADAPTIVE_RATIO_MIN;

    size_t nextTriTarget = static_cast<size_t>(
      static_cast<double>(currentTriCount) * adaptiveRatio);

    if (nextTriTarget < minTrianglesForLastLod)
      nextTriTarget = minTrianglesForLastLod;

    size_t nextIndicesTarget = nextTriTarget * 3;

    float lodTargetError = MESHLET_BASE_TARGET_ERROR *
                           std::pow(MESHLET_ERROR_GROWTH_FACTOR, static_cast<float>(lodIndex + 1));

    auto simplified = simplifyLod(
        currentIndices,
        positions,
        normals,
        nextIndicesTarget,
        lodTargetError);

    if (!simplified.has_value())
      break;

    if (static_cast<float>(simplified->indices.size()) >= static_cast<float>(currentIndices.size()) * MESHLET_INSUFFICIENT_RETRY_THRESHOLD)
    {
      auto aggressive = simplifyLod(
          currentIndices,
          positions,
          normals,
          nextIndicesTarget / 2,
          lodTargetError * MESHLET_AGGRESSIVE_RETRY_ERROR_MULTIPLIER);

      if (!aggressive.has_value() ||
          static_cast<float>(aggressive->indices.size()) >= static_cast<float>(currentIndices.size()) * MESHLET_INSUFFICIENT_RETRY_THRESHOLD)
        break;

      simplified = std::move(aggressive);
    }

    meshopt_optimizeVertexCache(
        simplified->indices.data(),
        simplified->indices.data(),
        simplified->indices.size(),
        positions.size());

    meshopt_optimizeOverdraw(
        simplified->indices.data(),
        simplified->indices.data(),
        simplified->indices.size(),
        &positions.data()->m_data[0],
        positions.size(),
        sizeof(Vec3),
        1.05f);

    currentIndices = std::move(simplified->indices);
    currentError += simplified->error;
  }

  for (size_t idx = 1; idx < result.lods.size(); ++idx)
    if (result.lods[idx].error < result.lods[idx - 1].error)
      result.lods[idx].error = result.lods[idx - 1].error;

  // Shadow caster LOD: coarsest LOD whose tracked absolute error fits the
  // shadow bound (LOD0 has zero error and always qualifies). Small meshes keep
  // LOD0 outright: their thin features would simplify away within the bound.
  result.shadowLodIndex = 0;
  if (!result.lods.empty() && result.lods[0].meshletCount > SHADOW_LOD_SMALL_MESH_MESHLETS)
  {
    for (size_t idx = 0; idx < result.lods.size(); ++idx)
      if (result.lods[idx].error <= SHADOW_LOD_ERROR_BOUND)
        result.shadowLodIndex = static_cast<uint32>(idx);
  }

  result.materialIdx = mesh.materialIdx;

  asset::buildRayTracingGeometry(result);

  return result;
}

// Ray tracing geometry: the LOD0 meshlets as a flat triangle list over a float32 vertex array with
// the first UV channel. The acceleration structures take a triangle list and reject the quantized
// half precision the meshlet pipeline stores, so this is a second copy of the finest level - the
// one ray tracing always wants. LOD0 is built first, which makes its meshlets and vertices the
// leading ranges of the arrays.
void asset::buildRayTracingGeometry(core::MeshletGeometry& result)
{
  if (result.lods.empty())
    return;

  const size_t meshletCount = result.lods.front().meshletCount;
  if (meshletCount == 0)
    return;

  const auto& lastMeshlet  = result.meshlets[meshletCount - 1];
  const size_t vertexCount = static_cast<size_t>(lastMeshlet.vertexOffset) + lastMeshlet.vertexCount;

  result.rtVertices.clear();
  result.rtVertices.reserve(vertexCount * RT_VERTEX_STRIDE_FLOATS);
  for (size_t idx = 0; idx < vertexCount; ++idx)
  {
    const auto& position   = result.vertexPos[idx];
    const auto& attributes = result.vertexAttrs[idx];
    result.rtVertices.push_back(meshopt_dequantizeHalf(position.x));
    result.rtVertices.push_back(meshopt_dequantizeHalf(position.y));
    result.rtVertices.push_back(meshopt_dequantizeHalf(position.z));
    result.rtVertices.push_back(meshopt_dequantizeHalf(attributes.tu));
    result.rtVertices.push_back(meshopt_dequantizeHalf(attributes.tv));
  }

  size_t triangleCount = 0;
  for (size_t idx = 0; idx < meshletCount; ++idx)
    triangleCount += result.meshlets[idx].triangleCount;

  result.rtIndices.clear();
  result.rtIndices.reserve(triangleCount * 3);
  for (size_t idx = 0; idx < meshletCount; ++idx)
  {
    const auto& meshlet = result.meshlets[idx];
    for (uint32 triangle = 0; triangle < meshlet.triangleCount; ++triangle)
    {
      // The meshlet triangle buffer packs three byte sized local vertex indices: the local index
      // is relative to the meshlet's own vertex block, so the global one adds its base.
      const uint32 packed = result.meshletTriangleIndices[meshlet.triangleOffset + triangle];
      result.rtIndices.push_back(meshlet.vertexOffset + ((packed >> 0) & 0xFF));
      result.rtIndices.push_back(meshlet.vertexOffset + ((packed >> 8) & 0xFF));
      result.rtIndices.push_back(meshlet.vertexOffset + ((packed >> 16) & 0xFF));
    }
  }
}


FVector<core::MeshletGeometry> asset::buildMeshlets(FVector<core::RawMeshData>& meshes)
{
  FVector<core::MeshletGeometry> geometries(meshes.size());

#pragma warning(push)
#pragma warning(disable : 4365)
  tbb::parallel_for(
      tbb::blocked_range<size_t>(0, meshes.size()),
      [&](const tbb::blocked_range<size_t>& range)
      {
        for (size_t idx = range.begin(); idx != range.end(); ++idx)
          geometries[idx] = buildMeshlets(meshes[idx]);
      });
#pragma warning(pop)

  return geometries;
}

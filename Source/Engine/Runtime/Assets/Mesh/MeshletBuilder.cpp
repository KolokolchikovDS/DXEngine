module;
#include <meshoptimizer.h>
module Engine.Runtime.Assets.MeshletBuilder;
import Engine.Foundation.Math;
import <algorithm>;
import <optional>;
import <cmath>;

namespace
{
  constexpr size_t c_maxVertices                   = 64;
  constexpr size_t c_maxTriangles                  = 124;
  constexpr size_t c_minTriangles                  = 96;
  constexpr float c_coneWeight                     = 0.5f;
  constexpr size_t c_maxLodCount                   = 12;
  constexpr size_t c_targetMeshletsAtLast          = 2;
  constexpr float c_simplifyRatio                  = 0.5f;
  constexpr float c_baseTargetError                = 0.2f;
  constexpr float c_errorGrowthFactor              = 2.0f;
  constexpr float c_insufficientReductionThreshold = 0.75f;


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
      static_cast<float>(currentCount) * c_insufficientReductionThreshold);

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
          targetError * 3.0f,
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
          targetError * 5.0f,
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
          targetError * 10.0f,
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


  size_t countMeshlets(size_t indexCount)
  {
    return meshopt_buildMeshletsBound(indexCount, c_maxVertices, c_maxTriangles);
  }


  void processMeshlets(
      const FVector<uint32>& indices,
      const FVector<Vec3>& positions,
      float lodError,
      float lodScale,
      core::MeshletGeometry& result)
  {
    if (indices.empty() || positions.empty())
      return;

    size_t maxMeshlets = meshopt_buildMeshletsBound(indices.size(), c_maxVertices, c_maxTriangles);
    FVector<meshopt_Meshlet> localMeshlets(maxMeshlets);
    FVector<uint32> localMeshletVertices(maxMeshlets * c_maxVertices);
    FVector<uint8> localMeshletTriangles(maxMeshlets * c_maxTriangles * 3);

    size_t meshletCount = meshopt_buildMeshlets(
        localMeshlets.data(),
        localMeshletVertices.data(),
        localMeshletTriangles.data(),
        indices.data(),
        indices.size(),
        &positions.data()->m_data[0],
        positions.size(),
        sizeof(Vec3),
        c_maxVertices,
        c_maxTriangles,
        c_coneWeight);

    localMeshlets.resize(meshletCount);

    core::MeshLod lodInfo;
    lodInfo.meshletOffset = static_cast<uint32>(result.meshlets.size());
    lodInfo.meshletCount  = static_cast<uint32>(meshletCount);
    lodInfo.error         = lodError * lodScale;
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

      core::BoundingSphere bound{
          .center = Vec3{bounds.center[0], bounds.center[1], bounds.center[2]},
          .radius = bounds.radius};
      result.meshletSpheres.push_back(bound);

      core::MeshletCone cone;
      cone.cone = (static_cast<uint32_t>(static_cast<uint8_t>(bounds.cone_axis_s8[0])) << 0) |
                  (static_cast<uint32_t>(static_cast<uint8_t>(bounds.cone_axis_s8[1])) << 8) |
                  (static_cast<uint32_t>(static_cast<uint8_t>(bounds.cone_axis_s8[2])) << 16) |
                  (static_cast<uint32_t>(static_cast<uint8_t>(bounds.cone_cutoff_s8)) << 24);
      result.meshletCones.push_back(cone);

      uint32 globalTriangleOffset = static_cast<uint32>(result.meshletTriangleIndices.size());

      for (uint32 i = 0; i < meshlet.triangle_count; ++i)
      {
        uint32 base = meshlet.triangle_offset + 3 * i;
        uint8 vIdx0 = localMeshletTriangles[base + 0];
        uint8 vIdx1 = localMeshletTriangles[base + 1];
        uint8 vIdx2 = localMeshletTriangles[base + 2];

        uint32 packed = (static_cast<uint32>(vIdx0) << 0) |
                        (static_cast<uint32>(vIdx1) << 8) |
                        (static_cast<uint32>(vIdx2) << 16);
        result.meshletTriangleIndices.push_back(packed);
      }

      uint32 globalVertexOffset = static_cast<uint32>(result.meshletVertexIndices.size());
      for (uint32 i = 0; i < meshlet.vertex_count; ++i)
        result.meshletVertexIndices.push_back(localMeshletVertices[meshlet.vertex_offset + i]);

      core::Meshlet em;
      em.triangleCount  = meshlet.triangle_count;
      em.triangleOffset = globalTriangleOffset;
      em.vertexCount    = meshlet.vertex_count;
      em.vertexOffset   = globalVertexOffset;
      result.meshlets.push_back(em);
    }
  }
}


core::MeshletGeometry asset::buildMeshlets(core::StandardMeshData& mesh)
{
  // Mesh Optimization
  constexpr auto vertexSize = sizeof(core::StandardMeshData::VertexType);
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
  
  // Fill vertex data
  core::MeshletGeometry result;
  result.vertexPositions.reserve(mesh.vertices.size());
  result.vertexAttributes.reserve(mesh.vertices.size());
  for (const auto& v : mesh.vertices)
  {
    result.vertexPositions.push_back(v.position);
    result.vertexAttributes.push_back(v.attributes);
  }

  // Dequantize positions 
  FVector<Vec3> positions(mesh.vertices.size());
  for (size_t i = 0; i < mesh.vertices.size(); ++i)
  {
    const auto& v = mesh.vertices[i];
    positions[i]  = Vec3(
        meshopt_dequantizeHalf(v.position.x),
        meshopt_dequantizeHalf(v.position.y),
        meshopt_dequantizeHalf(v.position.z));
  }

  // Dequantize normals
  FVector<Vec3> normals(mesh.vertices.size());
  for (size_t i = 0; i < mesh.vertices.size(); ++i)
  {
    const auto& v = mesh.vertices[i].attributes;
    normals[i]    = Vec3(
        static_cast<float>(v.normal & 1023) / 511.f - 1.f,
        static_cast<float>((v.normal >> 10) & 1023) / 511.f - 1.f,
        static_cast<float>((v.normal >> 20) & 1023) / 511.f - 1.f);
  }

  //  Compute mesh bounds 
  Vec3 center;
  for (const auto& v : positions)
    center += v;
  center /= static_cast<float>(positions.size());

  float radius = 0.f;
  for (const auto& v : positions)
    radius = std::max(radius, center.distance(v));

  result.meshBounds.center = center;
  result.meshBounds.radius = radius;

  // Build LODs and meshlets
  constexpr size_t minTrianglesForLastLod = c_minTriangles * c_targetMeshletsAtLast;

  FVector<uint32> currentIndices = mesh.indices;
  float currentError             = 0.0f;
  float lodScale                 = meshopt_simplifyScale(
      &positions.data()->m_data[0],
      positions.size(),
      sizeof(Vec3));

  size_t prevMeshletCount          = std::numeric_limits<size_t>::max();
  size_t stagnationCount           = 0;
  constexpr size_t c_maxStagnation = 1;

  for (size_t lodIndex = 0; lodIndex < c_maxLodCount; ++lodIndex)
  {
    processMeshlets(currentIndices, positions, currentError, lodScale, result);

    const auto& lastLod = result.lods.back();

    // Stop: reached target meshlet count 
    if (lastLod.meshletCount <= c_targetMeshletsAtLast)
      break;

    // Stop: meshlet count is not decreasing 
    if (lastLod.meshletCount >= prevMeshletCount)
    {
      ++stagnationCount;
      if (stagnationCount >= c_maxStagnation)
        break;
    }
    else
      stagnationCount = 0;
    
    prevMeshletCount = lastLod.meshletCount;

    // Stop: already at minimum triangle count 
    size_t currentTriCount = currentIndices.size() / 3;
    if (currentTriCount <= minTrianglesForLastLod)
      break;

    // Compute simplification target 
    // More aggressive ratio for later LODs to converge faster
    float adaptiveRatio = c_simplifyRatio;
    if (lodIndex >= 3)
      adaptiveRatio = 0.35f;
    if (lodIndex >= 6)
      adaptiveRatio = 0.25f;

    size_t nextTriTarget = static_cast<size_t>(
      static_cast<double>(currentTriCount) * adaptiveRatio);

    // Ensure we don't target below minimum, but do allow targeting it
    if (nextTriTarget < minTrianglesForLastLod)
      nextTriTarget = minTrianglesForLastLod;

    size_t nextIndicesTarget = nextTriTarget * 3;

    float lodTargetError = c_baseTargetError *
                           std::pow(c_errorGrowthFactor, static_cast<float>(lodIndex + 1));

    auto simplified = simplifyLod(
        currentIndices,
        positions,
        normals,
        nextIndicesTarget,
        lodTargetError);

    if (!simplified.has_value())
      break;

    //  Check if simplification actually reduced triangle count
    if (static_cast<float>(simplified->indices.size()) >= static_cast<float>(currentIndices.size()) * 0.95f)
    {
      // Almost no reduction — try one more time with much more aggressive settings
      auto aggressive = simplifyLod(
          currentIndices,
          positions,
          normals,
          nextIndicesTarget / 2,
          lodTargetError * 20.0f);

      if (!aggressive.has_value() ||
          static_cast<float>(aggressive->indices.size()) >= static_cast<float>(currentIndices.size()) * 0.95f)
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

  for (size_t i = 1; i < result.lods.size(); ++i)
    if (result.lods[i].error < result.lods[i - 1].error)
      result.lods[i].error = result.lods[i - 1].error;
  
  return result;
}
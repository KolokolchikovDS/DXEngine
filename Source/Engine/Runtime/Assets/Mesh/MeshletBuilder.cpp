module;
#include <meshoptimizer.h>
module Engine.Runtime.Assets.MeshletBuilder;
import Engine.Foundation.Math;
import <algorithm>;

namespace
{
  constexpr size_t c_maxVertices  = 64;
  constexpr size_t c_maxTriangles = 124;
  constexpr float c_coneWeight    = 0.5f;
  constexpr size_t c_lodCount     = 7;
  constexpr float c_lodThreshold  = 0.5f;
  constexpr float c_targetError   = 0.2f;


  void processMeshlets(
      const FVector<uint32>& indices,
      const FVector<Vec3>& vertices,
      float lodError,
      float lodScale,
      core::MeshletGeometry& result)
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
        &vertices.data()->m_data[0],
        vertices.size(),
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
          &vertices.data()->m_data[0],
          vertices.size(),
          sizeof(Vec3));

      core::BoundingSphere bound{.center = Vec3{bounds.center[0], bounds.center[1], bounds.center[2]}, .radius = bounds.radius};
      result.meshletSpheres.push_back(bound);

      core::MeshletCone cone;
      cone.cone |= (static_cast<uint32_t>(static_cast<uint8_t>(bounds.cone_axis_s8[0])) << 0);
      cone.cone |= (static_cast<uint32_t>(static_cast<uint8_t>(bounds.cone_axis_s8[1])) << 8);
      cone.cone |= (static_cast<uint32_t>(static_cast<uint8_t>(bounds.cone_axis_s8[2])) << 16);
      cone.cone |= (static_cast<uint32_t>(static_cast<uint8_t>(bounds.cone_cutoff_s8)) << 24);
      result.meshletCones.push_back(cone);

      uint32 globalTriangleOffset = static_cast<uint32>(result.meshletTriangleIndices.size());

      for (uint32 i = 0; i < meshlet.triangle_count; ++i)
      {
        uint32 i0 = 3 * i + 0 + meshlet.triangle_offset;
        uint32 i1 = 3 * i + 1 + meshlet.triangle_offset;
        uint32 i2 = 3 * i + 2 + meshlet.triangle_offset;

        uint8 vIdx0 = localMeshletTriangles[i0];
        uint8 vIdx1 = localMeshletTriangles[i1];
        uint8 vIdx2 = localMeshletTriangles[i2];

        uint32 packed = ((static_cast<uint32>(vIdx0) & 0xFF) << 0) |
                        ((static_cast<uint32>(vIdx1) & 0xFF) << 8) |
                        ((static_cast<uint32>(vIdx2) & 0xFF) << 16);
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
  constexpr auto vertexSize = sizeof(core::StandardMeshData::VertexType);

  // Mesh Optimization 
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

  // fill result vertex positions and attributes
  result.vertexPositions.reserve(mesh.vertices.size());
  result.vertexAttributes.reserve(mesh.vertices.size());
  for (const auto& v : mesh.vertices)
  {
    result.vertexPositions.push_back(v.position);
    result.vertexAttributes.push_back(v.attributes);
  }

  // Dequantization of vertex positions and normals for subsequent bounding sphere computation and mesh simplification.
  FVector<Vec3> positions(mesh.vertices.size());
  for (size_t i = 0; i < mesh.vertices.size(); ++i)
  {
    const auto& v = mesh.vertices[i];
    positions[i]  = Vec3(meshopt_dequantizeHalf(v.position.x), meshopt_dequantizeHalf(v.position.y), meshopt_dequantizeHalf(v.position.z));
  }

  FVector<Vec3> normals(mesh.vertices.size());
  for (size_t i = 0; i < mesh.vertices.size(); ++i)
  {
    const auto& v = mesh.vertices[i].attributes;
    normals[i]    = Vec3((v.normal & 1023) / 511.f - 1.f, ((v.normal >> 10) & 1023) / 511.f - 1.f, ((v.normal >> 20) & 1023) / 511.f - 1.f);
  }

  // Calculate mesh bounds
  Vec3 center;
  for (const auto& v : positions)
    center += v;
  center /= static_cast<float>(positions.size());

  float radius = 0;
  for (auto& v : positions)
    radius = std::max(radius, center.distance(v));

  result.bounds.center = Vec3{center.x(), center.y(), center.z()};
  result.bounds.radius = radius;


  // Build LOD and meshlets
  FVector<uint32> currentIndices = mesh.indices;
  float currentError             = 0.0f;
  float lodScale                 = meshopt_simplifyScale(&positions.data()->m_data[0], positions.size(), sizeof(Vec3));

  for (size_t i = 0; i < c_lodCount; ++i)
  {
    processMeshlets(currentIndices, positions, currentError, lodScale, result);
    if (i == c_lodCount - 1)
      break;

    float lodTargetError     = c_targetError * static_cast<float>(1 << (i + 1));
    size_t nextIndicesTarget = size_t(double(currentIndices.size()) * c_lodThreshold);

    if (nextIndicesTarget < 126)
      nextIndicesTarget = 0;

    if (nextIndicesTarget == 0)
      break;

    FVector<uint32> nextIndices(currentIndices.size());
    float simplificationError = 0.f;

    const float normalWeights[3] = {0.5f, 0.5f, 0.5f};

    size_t nextIndexCount = meshopt_simplifyWithAttributes(
        nextIndices.data(),
        currentIndices.data(),
        currentIndices.size(),
        &positions.data()->m_data[0],
        positions.size(),
        sizeof(Vec3),
        &normals.data()->m_data[0],
        sizeof(Vec3),
        normalWeights,
        3,
        nullptr,
        nextIndicesTarget,
        lodTargetError,
        meshopt_SimplifySparse,
        &simplificationError
        );

    if (nextIndexCount > currentIndices.size() * 0.7f)
    {
      nextIndexCount = meshopt_simplify(
          nextIndices.data(),
          currentIndices.data(),
          currentIndices.size(),
          &positions.data()->m_data[0],
          positions.size(),
          sizeof(Vec3),
          nextIndicesTarget,
          lodTargetError,
          meshopt_SimplifySparse,
          &simplificationError);
    }

    if (nextIndexCount > currentIndices.size() * 0.7f)
    {
      nextIndexCount = meshopt_simplify(
          nextIndices.data(),
          currentIndices.data(),
          currentIndices.size(),
          &positions.data()->m_data[0],
          positions.size(),
          sizeof(Vec3),
          nextIndicesTarget,
          lodTargetError,
          meshopt_SimplifyRegularize,
          &simplificationError);
    }

    if (nextIndexCount > currentIndices.size() * 0.7f)
    {
      float aggressiveError = lodTargetError * 2.0f;

      nextIndexCount = meshopt_simplify(
          nextIndices.data(),
          currentIndices.data(),
          currentIndices.size(),
          &positions.data()->m_data[0],
          positions.size(),
          sizeof(Vec3),
          nextIndicesTarget,
          aggressiveError,
          meshopt_SimplifyPermissive,
          &simplificationError);
    }

    if (nextIndexCount > currentIndices.size() * 0.7f)
    {
      float aggressiveError = lodTargetError * 5.0f;

      nextIndexCount = meshopt_simplify(
          nextIndices.data(),
          currentIndices.data(),
          currentIndices.size(),
          &positions.data()->m_data[0],
          positions.size(),
          sizeof(Vec3),
          nextIndicesTarget,
          aggressiveError,
          meshopt_SimplifyPermissive,
          &simplificationError);
    }

    if (nextIndexCount == 0)
      break;

    if (nextIndexCount == currentIndices.size())
      continue;


    nextIndices.resize(nextIndexCount);

    meshopt_optimizeVertexCache(nextIndices.data(), nextIndices.data(), nextIndices.size(), result.vertexPositions.size());
    meshopt_optimizeOverdraw(
        nextIndices.data(),
        nextIndices.data(),
        nextIndices.size(),
        &positions.data()->m_data[0],
        positions.size(),
        sizeof(Vec3),
        1.05f
        );
    currentIndices = std::move(nextIndices);
    currentError += simplificationError;
  }

  return result;
}
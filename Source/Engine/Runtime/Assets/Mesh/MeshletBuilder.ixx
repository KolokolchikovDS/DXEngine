module;
#include <meshoptimizer.h>
export module Engine.Runtime.Assets.MeshletBuilder;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;

namespace asset
{
  constexpr size_t c_maxVertices  = 64;
  constexpr size_t c_maxTriangles = 124;
  constexpr float c_coneWeight    = 0.0f;

  export core::SMeshletGeometry buildMeshlets(core::SMeshRawData& mesh)
  {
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

    meshopt_optimizeVertexFetch(mesh.vertices.data(), mesh.indices.data(), mesh.indices.size(), mesh.vertices.data(), mesh.vertices.size(), sizeof(core::SVertex));
    
    core::SMeshletGeometry result;

    FVector<meshopt_Meshlet> meshlets;
    FVector<uint32> meshletVertices;
    FVector<uint8> meshletTriangles;


    const size_t maxMeshlets = meshopt_buildMeshletsBound(mesh.indices.size(), c_maxVertices, c_maxTriangles);

    meshlets.resize(maxMeshlets);
    meshletVertices.resize(mesh.indices.size());
    meshletTriangles.resize(mesh.indices.size());

    auto meshletCount = meshopt_buildMeshlets(
        meshlets.data(),
        meshletVertices.data(),
        meshletTriangles.data(),
        mesh.indices.data(),
        mesh.indices.size(),
        &mesh.vertices.data()->pos.m_data[0],
        mesh.vertices.size(),
        sizeof(core::SVertex),
        c_maxVertices,
        c_maxTriangles,
        c_coneWeight);

    const meshopt_Meshlet& last = meshlets[meshletCount - 1];

    meshletVertices.resize(last.vertex_offset + last.vertex_count);
    meshletTriangles.resize(last.triangle_offset + last.triangle_count * 3);
    meshlets.resize(meshletCount);


    result.meshletTriangles.reserve(meshlets.size());
    result.meshlets.reserve(meshlets.size());

    for (auto& m : meshlets)
    {
      meshopt_optimizeMeshlet(&meshletVertices[m.vertex_offset], &meshletTriangles[m.triangle_offset], m.triangle_count, m.vertex_count);
      
      auto bounds = meshopt_computeMeshletBounds(
          &meshletVertices[m.vertex_offset],
          &meshletTriangles[m.triangle_offset],
          m.triangle_count,
          &mesh.vertices.data()->pos.m_data[0],
          mesh.vertices.size(),
          sizeof(core::SVertex));
      result.meshletBounds.push_back(Vec4{bounds.center[0], bounds.center[1], bounds.center[2], bounds.radius});


      uint32 triangleOffset = static_cast<uint32>(result.meshletTriangles.size());
      for (uint32 i = 0; i < m.triangle_count; ++i)
      {
        uint32 i0 = 3 * i + 0 + m.triangle_offset;
        uint32 i1 = 3 * i + 1 + m.triangle_offset;
        uint32 i2 = 3 * i + 2 + m.triangle_offset;

        uint8 vIdx0   = meshletTriangles[i0];
        uint8 vIdx1   = meshletTriangles[i1];
        uint8 vIdx2   = meshletTriangles[i2];
        uint32 packed = ((static_cast<uint32>(vIdx0) & 0xFF) << 0) |
                        ((static_cast<uint32>(vIdx1) & 0xFF) << 8) |
                        ((static_cast<uint32>(vIdx2) & 0xFF) << 16);
        result.meshletTriangles.push_back(packed);
      }

      m.triangle_offset = triangleOffset;

      core::SMeshlet em;
      em.triangleCount  = m.triangle_count;
      em.triangleOffset = m.triangle_offset;
      em.vertexCount    = m.vertex_count;
      em.vertexOffset   = m.vertex_offset;
      result.meshlets.push_back(em);
    }

    result.vertices        = std::move(mesh.vertices);
    result.meshletVertices = std::move(meshletVertices);
    return result;
  }
}
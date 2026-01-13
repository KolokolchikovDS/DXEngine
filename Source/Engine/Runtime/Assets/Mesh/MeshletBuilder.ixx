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

  export void buildMeshlets(const core::SMeshRawData& mesh)
  {
    FVector<meshopt_Meshlet> meshlets;
    FVector<uint32> meshletVertices;
    FVector<uint8> meshletTriangles;

    const size_t maxMeshlets = meshopt_buildMeshletsBound(mesh.indices.size(), c_maxVertices, c_maxTriangles);

    meshlets.resize(maxMeshlets);
    meshletVertices.resize(mesh.indices.size());
    meshletTriangles.resize(mesh.indices.size());

    auto meshletCount = meshopt_buildMeshlets(meshlets.data(), meshletVertices.data(), meshletTriangles.data(), mesh.indices.data(),
    mesh.indices.size(), &mesh.vertices.data()->pos.m_data[0], mesh.vertices.size(), sizeof(core::SVertex), c_maxVertices, c_maxTriangles, c_coneWeight);

    const meshopt_Meshlet& last = meshlets[meshletCount - 1];

    meshletVertices.resize(last.vertex_offset + last.vertex_count);
    meshletTriangles.resize(last.triangle_offset + last.triangle_count * 3);
    meshlets.resize(meshletCount);
  }
}
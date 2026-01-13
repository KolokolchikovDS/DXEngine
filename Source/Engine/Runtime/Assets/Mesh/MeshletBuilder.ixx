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

    // repack meshletTriangles to  uin32
    FVector<uint32> meshletTrianglesU32;
    meshletTrianglesU32.reserve(meshlets.size());
    for (auto& m : meshlets)
    {
      uint32 triangleOffset = static_cast<uint32>(meshletTrianglesU32.size());
      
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
        meshletTrianglesU32.push_back(packed);
      }
      
      m.triangle_offset = triangleOffset;
    }
  }
}
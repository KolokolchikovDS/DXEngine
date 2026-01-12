module;
#include <fastgltf/core.hpp>
#include <fastgltf/tools.hpp>
#include <fastgltf/types.hpp>
#include <meshoptimizer.h>

export module Engine.Runtime.Assets.GLTFfImporter;

import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;

import <vector>;
import <filesystem>;
import <variant>;

namespace asset
{
  export struct SGltfImportOptions
  {
    bool optimizeVertexCache = true;
    bool optimizeOverdraw    = true;
    bool optimizeVertexFetch = true;
    bool generateTangents    = false;
  };

  export std::vector<core::SMeshRawData> loadMeshFromGltfFile(const std::filesystem::path&, SGltfImportOptions = {});


  std::vector<core::SMeshRawData> processAsset(const fastgltf::Asset&, const SGltfImportOptions&);
  core::SMeshRawData processPrimitive(const fastgltf::Asset&, const fastgltf::Primitive&, const SGltfImportOptions&);

  std::vector<core::SMeshRawData> loadMeshFromGltfFile(const std::filesystem::path& path, SGltfImportOptions options)
  {
    if (!std::filesystem::exists(path))
    {
      logError("Failed to find ", path.c_str());
      return {};
    }

    fastgltf::Parser parser{};

    auto data = fastgltf::GltfDataBuffer::FromPath(path);
    if (data.error() != fastgltf::Error::None)
    {
      logError("Failed to load Gltf file");
      return {};
    }

    constexpr auto gltfOptions =
        fastgltf::Options::DontRequireValidAssetMember |
        fastgltf::Options::LoadExternalBuffers |
        fastgltf::Options::LoadExternalImages |
        fastgltf::Options::GenerateMeshIndices;

    auto asset = parser.loadGltf(data.get(), path.parent_path(), gltfOptions);
    if (asset.error() != fastgltf::Error::None)
    {
      logError(fastgltf::getErrorMessage(asset.error()));
      return {};
    }

    return processAsset(asset.get(), options);
  }

  std::vector<core::SMeshRawData> processAsset(const fastgltf::Asset& asset, const SGltfImportOptions& options)
  {
    std::vector<core::SMeshRawData> resultMeshes;

    for (const auto& mesh : asset.meshes)
      for (const auto& primitive : mesh.primitives)
        resultMeshes.push_back(processPrimitive(asset, primitive, options));

    return resultMeshes;
  }

  core::SMeshRawData processPrimitive(const fastgltf::Asset& asset, const fastgltf::Primitive& primitive, const SGltfImportOptions& options)
  {
    core::SMeshRawData rawData;

    std::vector<Vec3> positions;
    std::vector<Vec3> normals;
    std::vector<Vec3> tangents;
    std::vector<Vec2> uvs;
    std::vector<uint32> indices;

    if (primitive.indicesAccessor.has_value())
    {
      const auto& accessor = asset.accessors[primitive.indicesAccessor.value()];
      indices.resize(accessor.count);
      fastgltf::copyFromAccessor<uint32>(asset, accessor, indices.data());
    }

    // POSITION
    if (auto it = primitive.findAttribute("POSITION"); it != primitive.attributes.end())
    {
      const auto& accessor = asset.accessors[it->accessorIndex];
      if (accessor.bufferViewIndex.has_value())
      {
        positions.resize(accessor.count);

        fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
            asset,
            accessor,
            [&](fastgltf::math::fvec3 pos, std::size_t idx)
            {
              positions[idx] = Vec3{pos.x(), pos.y(), pos.z()};
            });
      }
      else
        logError("POSITION accessor does not have value");
    }

    auto vertexCount = positions.size();

    // NORMAL
    if (auto it = primitive.findAttribute("NORMAL"); it != primitive.attributes.end())
    {
      const auto& accessor = asset.accessors[it->accessorIndex];
      if (accessor.bufferViewIndex.has_value())
      {
        normals.resize(vertexCount);
        fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
           asset,
           accessor,
           [&](fastgltf::math::fvec3 pos, std::size_t idx)
           {
             normals[idx] = Vec3{pos.x(), pos.y(), pos.z()};
           });
      }
      else
      {
        logError("NORMAL accessor does not have value");
        normals.resize(vertexCount, {0, 1, 0});
      }
    }
    else
    {
      normals.resize(vertexCount, {0, 1, 0});
    }

    // TEXCOORD_0
    if (auto it = primitive.findAttribute("TEXCOORD_0"); it != primitive.attributes.end())
    {
      const auto& accessor = asset.accessors[it->accessorIndex];
      if (accessor.bufferViewIndex.has_value())
      {
        uvs.resize(vertexCount);
        fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec2>(
           asset,
           accessor,
           [&](fastgltf::math::fvec2 pos, std::size_t idx)
           {
             uvs[idx] = Vec2{pos.x(), pos.y()};
           });
      }
      else
      {
        logError("TEXCOORD_0 accessor does not have value");
        uvs.resize(vertexCount, {0, 0});
      }
    }
    else
    {
      uvs.resize(vertexCount, {0, 0});
    }

    // TANGENT
    if (auto it = primitive.findAttribute("TANGENT"); it != primitive.attributes.end())
    {
      const auto& accessor = asset.accessors[it->accessorIndex];
      if (accessor.bufferViewIndex.has_value())
      {
        normals.resize(vertexCount);
        fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
           asset,
           accessor,
           [&](fastgltf::math::fvec3 pos, std::size_t idx)
           {
             tangents[idx] = Vec3{pos.x(), pos.y(), pos.z()};
           });
      }
      else
      {
        logError("TANGENT accessor does not have value");
        tangents.resize(vertexCount, {0, 1, 0});
      }
    }
    else
    {
      tangents.resize(vertexCount, {0, 1, 0});
    }

    rawData.indices.resize(indices.size());
    rawData.vertices.resize(vertexCount);

    return rawData;
  }
}
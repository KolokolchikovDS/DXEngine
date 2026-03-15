module;
#include <fastgltf/core.hpp>
#include <fastgltf/tools.hpp>
#include <fastgltf/types.hpp>
#include <meshoptimizer.h>
module Engine.Runtime.Assets.GLTFfImporter;

import Engine.Foundation.Logger;
import Engine.Foundation.FileSystem;
import Engine.Foundation.Math;

import <concepts>;

namespace
{
  template <typename T>
  void checkVecAndResize(FVector<T>& vec, size_t vertexCount, T defaultValue )
  {
    if (vec.size() == 0 || vec.size() < vertexCount)
      vec.resize(vertexCount, defaultValue);
  }


  using AttributeGetterFunc = std::function<void(const fastgltf::Asset&, const fastgltf::Accessor&)>;

  template <typename TVec>
    requires std::is_same_v<TVec, Vec2> || std::is_same_v<TVec, Vec3>
  void processAttribute(
      const fastgltf::Asset& asset,
      const fastgltf::Primitive& primitive,
      std::string_view attrName,
      AttributeGetterFunc func)
  {
    if (auto it = primitive.findAttribute(attrName); it != primitive.attributes.end())
    {
      const auto& accessor = asset.accessors[it->accessorIndex];
      if (accessor.bufferViewIndex.has_value())
      {
        func(asset, accessor);
        return;
      }
    }
    logWarning(attrName, " accessor does not have value or attribute");
  }


  core::SMeshRawData processPrimitive(
      const fastgltf::Asset& asset,
      const fastgltf::Primitive& primitive,
      const asset::SGltfImportOptions&)
  {
    core::SMeshRawData result;

    FVector<Vec3> positions;
    FVector<Vec3> normals;
    FVector<Vec3> tangents;
    FVector<Vec2> uvs;
    FVector<uint32> indices;

    if (primitive.indicesAccessor.has_value())
    {
      const auto& accessor = asset.accessors[primitive.indicesAccessor.value()];
      indices.resize(accessor.count);
      fastgltf::copyFromAccessor<uint32>(asset, accessor, indices.data());
    }

    processAttribute<Vec3>(
        asset,
        primitive,
        "POSITION",
        [&positions](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          positions.resize(acc.count);

          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
              ass,
              acc,
              [&](fastgltf::math::fvec3 pos, std::size_t idx)
              {
                positions[idx] = Vec3{pos.x(), pos.y(), pos.z()};
              });
        });

    if (positions.size() == 0)
    {
      logError("Mesh does not have vertex positions");
      return {};
    }

    auto vertexCount = positions.size();

    // NORMAL
    processAttribute<Vec3>(
        asset,
        primitive,
        "NORMAL",
        [&normals](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          normals.resize(acc.count);

          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
              ass,
              acc,
              [&](fastgltf::math::fvec3 pos, std::size_t idx)
              {
                normals[idx] = Vec3{pos.x(), pos.y(), pos.z()};
              });
        });
    checkVecAndResize(normals, vertexCount, {0.0f, 0.0f, 1.0f});

    // TEXCOORD_0
    processAttribute<Vec2>(
        asset,
        primitive,
        "TEXCOORD_0",
        [&uvs](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          uvs.resize(acc.count);

          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec2>(
              ass,
              acc,
              [&](fastgltf::math::fvec2 pos, std::size_t idx)
              {
                uvs[idx] = Vec2{pos.x(), pos.y()};
              });
        });
    checkVecAndResize(uvs, vertexCount, {0.0f, 0.0f});

    // TANGENT
    processAttribute<Vec3>(
        asset,
        primitive,
        "TANGENT",
        [&tangents](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          tangents.resize(acc.count);

          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
              ass,
              acc,
              [&](fastgltf::math::fvec3 pos, std::size_t idx)
              {
                tangents[idx] = Vec3{pos.x(), pos.y(), pos.z()};
              });
        });
    checkVecAndResize(tangents, vertexCount, {0.0f, 1.0f, 0.0f});

    result.indices.resize(indices.size());
    std::memcpy(result.indices.data(), indices.data(), sizeof(std::vector<uint32>::value_type) * indices.size());

    result.vertices.resize(vertexCount);
    for (int i = 0; i < vertexCount; ++i)
    {
      result.vertices[i].pos     = std::move(positions[i]);
      result.vertices[i].normal  = std::move(normals[i]);
      result.vertices[i].texUV   = std::move(uvs[i]);
      result.vertices[i].tangent = std::move(tangents[i]);
    }

    return result;
  }

  std::vector<core::SMeshRawData> processAsset(const fastgltf::Asset& asset, const asset::SGltfImportOptions& options)
  {
    std::vector<core::SMeshRawData> resultMeshes;

    for (const auto& mesh : asset.meshes)
      for (const auto& primitive : mesh.primitives)
        resultMeshes.push_back(processPrimitive(asset, primitive, options));

    return resultMeshes;
  }

  std::vector<core::SMeshRawData> loadMeshFromGltfFileImpl(const std::filesystem::path& path, asset::SGltfImportOptions options)
  {
    fastgltf::Parser parser{};

    auto data = fastgltf::GltfDataBuffer::FromPath(path);
    if (data.error() != fastgltf::Error::None)
    {
      logError("Failed to load Gltf file");
      return {};
    }

    auto asset = parser.loadGltf(data.get(), path.parent_path(), fastgltf::Options::LoadExternalBuffers);
    if (asset.error() != fastgltf::Error::None)
    {
      logError(fastgltf::getErrorMessage(asset.error()));
      return {};
    }

    return processAsset(asset.get(), options);
  }
}


namespace asset
{
  std::vector<core::SMeshRawData> loadMeshFromGltfFile(const FString& name)
  {
    FString fileName     = name + ".gltf"; //TODO:: add .glb
    const auto meshesPath = efs::getDirectoryWithExecutable() / "Resources" / "Meshes";
    const auto filePath      = meshesPath / fileName;

    if (!std::filesystem::exists(filePath)) // TODO: need implement safe filesystem
    {
      logError("Failed to find ", filePath.c_str());
      return {};
    }

    return loadMeshFromGltfFileImpl(filePath, asset::SGltfImportOptions{});
  }
}
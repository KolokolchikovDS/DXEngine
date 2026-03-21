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
import <cassert>;

namespace
{
  using AttributeGetterFunc = std::function<void(const fastgltf::Asset&, const fastgltf::Accessor&)>;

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


  core::MeshRawData processPrimitive(
      const fastgltf::Asset& asset,
      const fastgltf::Primitive& primitive,
      const asset::SGltfImportOptions&)
  {
    core::MeshRawData result;
    
    if (primitive.indicesAccessor.has_value())
    {
      const auto& accessor = asset.accessors[primitive.indicesAccessor.value()];
      result.indices.resize(accessor.count);
      fastgltf::copyFromAccessor<uint32>(asset, accessor, result.indices.data());
    }

    processAttribute(
        asset,
        primitive,
        "POSITION",
        [&](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          result.vPos.resize(acc.count);

          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
              ass,
              acc,
              [&](fastgltf::math::fvec3 pos, std::size_t idx)
              {
                result.vPos[idx].x = meshopt_quantizeHalf(pos.x());
                result.vPos[idx].y = meshopt_quantizeHalf(pos.y());
                result.vPos[idx].z = meshopt_quantizeHalf(pos.z());
              });
        });

    if (result.vPos.size() == 0)
    {
      logError("Mesh does not have vertex positions");
      return {};
    }

    result.vInfo.resize(result.vPos.size(), {}); 

    // NORMAL
    processAttribute(
        asset,
        primitive,
        "NORMAL",
        [&](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          assert(result.vPos.size() == acc.count);
          result.vInfo.resize(acc.count);

          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
              ass,
              acc,
              [&](fastgltf::math::fvec3 norm, std::size_t idx)
              {
                float nx = norm.x();
                float ny = norm.y();
                float nz = norm.z();

                result.vInfo[idx].normal = (meshopt_quantizeSnorm(nx, 10) + 511) |
                                       (meshopt_quantizeSnorm(ny, 10) + 511) << 10 |
                                       (meshopt_quantizeSnorm(nz, 10) + 511) << 20;
              });
        });

    // TANGENT
    processAttribute(
        asset,
        primitive,
        "TANGENT",
        [&](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          assert(result.vPos.size() == acc.count);

          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec4>(
              ass,
              acc,
              [&](fastgltf::math::fvec4 tang, std::size_t idx)
              {
                float tx   = tang.x();
                float ty   = tang.y();
                float tz   = tang.z();
                float tsum = fabsf(tx) + fabsf(ty) + fabsf(tz);
                float tu   = tz >= 0 ? tx / tsum : (1 - fabsf(ty / tsum)) * (tx >= 0 ? 1 : -1);
                float tv   = tz >= 0 ? ty / tsum : (1 - fabsf(tx / tsum)) * (ty >= 0 ? 1 : -1);

                result.vInfo[idx].tp = (meshopt_quantizeSnorm(tu, 8) + 127) | (meshopt_quantizeSnorm(tv, 8) + 127) << 8;
                result.vInfo[idx].normal |= (tang.w() >= 0 ? 0 : 1) << 30;
              });
        });

    // TEXCOORD_0
    processAttribute(
        asset,
        primitive,
        "TEXCOORD_0",
        [&](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          assert(result.vPos.size() == acc.count);

          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec2>(
              ass,
              acc,
              [&](fastgltf::math::fvec2 uv, std::size_t idx)
              {
                result.vInfo[idx].texCoordU = meshopt_quantizeHalf(uv.x());
                result.vInfo[idx].texCoordV = meshopt_quantizeHalf(uv.y());
              });
        });

    return result;
  }

  std::vector<core::MeshRawData> processAsset(const fastgltf::Asset& asset, const asset::SGltfImportOptions& options)
  {
    std::vector<core::MeshRawData> resultMeshes;

    for (const auto& mesh : asset.meshes)
      for (const auto& primitive : mesh.primitives)
        resultMeshes.push_back(processPrimitive(asset, primitive, options));

    return resultMeshes;
  }

  std::vector<core::MeshRawData> loadMeshFromGltfFileImpl(const std::filesystem::path& path, asset::SGltfImportOptions options)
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
  std::vector<core::MeshRawData> loadMeshFromGltfFile(std::string_view name)
  {
    FString fileName      = FString{name} + ".gltf"; //TODO:: add .glb
    const auto meshesPath = efs::getDirectoryWithExecutable() / "Resources" / "Meshes";
    const auto filePath   = meshesPath / fileName;

    if (!std::filesystem::exists(filePath)) // TODO: need implement safe filesystem
    {
      logError("Failed to find ", filePath.c_str());
      return {};
    }

    return loadMeshFromGltfFileImpl(filePath, asset::SGltfImportOptions{});
  }
}
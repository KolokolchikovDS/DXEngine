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


  core::StandardMeshData processPrimitive(
      const fastgltf::Asset& asset,
      const fastgltf::Primitive& primitive)
  {
    core::StandardMeshData result;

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
          result.vertices.resize(acc.count);

          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
              ass,
              acc,
              [&](fastgltf::math::fvec3 pos, std::size_t idx)
              {
                result.vertices[idx].position.x = meshopt_quantizeHalf(pos.x());
                result.vertices[idx].position.y = meshopt_quantizeHalf(pos.y());
                result.vertices[idx].position.z = meshopt_quantizeHalf(pos.z());
              });
        });

    if (result.vertices.size() == 0)
    {
      logError("Mesh does not have vertex positions");
      return {};
    }

    // NORMAL
    processAttribute(
        asset,
        primitive,
        "NORMAL",
        [&](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          assert(result.vertices.size() == acc.count);

          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
              ass,
              acc,
              [&](fastgltf::math::fvec3 norm, std::size_t idx)
              {
                float nx = norm.x();
                float ny = norm.y();
                float nz = norm.z();

                result.vertices[idx].attributes.normal =
                    ((meshopt_quantizeSnorm(nx, 10) + 511) & 0x3FF) |
                    (((meshopt_quantizeSnorm(ny, 10) + 511) & 0x3FF) << 10) |
                    (((meshopt_quantizeSnorm(nz, 10) + 511) & 0x3FF) << 20);
              });
        });

    // TANGENT
    processAttribute(
        asset,
        primitive,
        "TANGENT",
        [&](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          assert(result.vertices.size() == acc.count);

          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec4>(
              ass,
              acc,
              [&](fastgltf::math::fvec4 tang, std::size_t idx)
              {
                float tx   = tang.x();
                float ty   = tang.y();
                float tz   = tang.z();
                float tsum = fabsf(tx) + fabsf(ty) + fabsf(tz);
                if (tsum < 1e-6f)
                {
                  result.vertices[idx].attributes.tangent = 127 | (127 << 8);
                  return;
                }

                float tu = tz >= 0 ? tx / tsum : (1 - fabsf(ty / tsum)) * (tx >= 0 ? 1 : -1);
                float tv = tz >= 0 ? ty / tsum : (1 - fabsf(tx / tsum)) * (ty >= 0 ? 1 : -1);

                result.vertices[idx].attributes.tangent =
                    ((meshopt_quantizeSnorm(tu, 8) + 127) & 0xFF) |
                    (((meshopt_quantizeSnorm(tv, 8) + 127) & 0xFF) << 8);

                result.vertices[idx].attributes.normal |= (tang.w() >= 0 ? 0 : 1) << 30;
              });
        });

    // TEXCOORD_0
    processAttribute(
        asset,
        primitive,
        "TEXCOORD_0",
        [&](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          assert(result.vertices.size() == acc.count);

          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec2>(
              ass,
              acc,
              [&](fastgltf::math::fvec2 uv, std::size_t idx)
              {
                result.vertices[idx].attributes.texCoordU = meshopt_quantizeHalf(uv.x());
                result.vertices[idx].attributes.texCoordV = meshopt_quantizeHalf(uv.y());
              });
        });

    return result;
  }

  FVector<core::StandardMeshData> processAsset(const fastgltf::Asset& asset)
  {
    FVector<core::StandardMeshData> resultMeshes;
    // TODO: refac this - need loading scene instead single mesh.
    for (const auto& mesh : asset.meshes)
      for (const auto& primitive : mesh.primitives)
        resultMeshes.push_back(processPrimitive(asset, primitive));

    return resultMeshes;
  }

  FVector<core::StandardMeshData> loadMeshFromGltfFileImpl(const std::filesystem::path& path)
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

    return processAsset(asset.get());
  }
}


namespace asset
{
  FVector<core::StandardMeshData> loadMeshFromGltfFile(std::string_view name)
  {
    const auto meshFolder = efs::getDirectoryWithExecutable() / "Resources" / "Meshes" / name;
    if (!efs::folderExists(meshFolder))
    {
      logError("Mesh folder not found: ", meshFolder.string());
      return {};
    }

    std::filesystem::path glbCandidate;
    std::filesystem::path gltfCandidate;

    for (const auto& entry : std::filesystem::directory_iterator(meshFolder))
    {
      if (!efs::fileExists(entry.path()))
        continue;

      const auto ext = entry.path().extension().string();

      if (ext == ".glb")
      {
        glbCandidate = entry.path();
        break;
      }

      if (ext == ".gltf" && gltfCandidate.empty())
        gltfCandidate = entry.path();
    }

    const auto& filePath = !glbCandidate.empty() ? glbCandidate : gltfCandidate;

    if (filePath.empty())
    {
      logError("No .gltf or .glb file found in: ", meshFolder.string());
      return {};
    }

    logInfo("Loading mesh from: ", filePath.string());
    return loadMeshFromGltfFileImpl(filePath);
  }
}
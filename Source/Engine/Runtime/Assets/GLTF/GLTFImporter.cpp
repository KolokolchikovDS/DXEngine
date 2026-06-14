module;
#include <fastgltf/core.hpp>
#include <fastgltf/tools.hpp>
#include <fastgltf/types.hpp>
#include <meshoptimizer.h>
#include <concepts>
#include <cassert>
#include <vector>
#include <filesystem>
#include <string>
module Engine.Runtime.Assets.GLTFfImporter;

import Engine.Foundation.Logger;
import Engine.Foundation.FileSystem;
import Engine.Foundation.Math;



namespace
{
  using AttributeGetterFunc = std::function<void(const fastgltf::Asset&, const fastgltf::Accessor&)>;

  void processAttribute(
      const fastgltf::Asset& asset,
      const fastgltf::Primitive& primitive,
      std::string_view attrName,
      const AttributeGetterFunc& func)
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


  core::RawMeshData processPrimitive(
      const fastgltf::Asset& asset,
      const fastgltf::Primitive& primitive)
  {
    core::RawMeshData result;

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
                result.vertices[idx].x = meshopt_quantizeHalf(pos.x());
                result.vertices[idx].y = meshopt_quantizeHalf(pos.y());
                result.vertices[idx].z = meshopt_quantizeHalf(pos.z());
              });
        });

    if (result.vertices.empty())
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
          // TODO: need populate container by default if acc.size < result.vertexPos.size()
          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
              ass,
              acc,
              [&](fastgltf::math::fvec3 norm, std::size_t idx)
              {
                const float nx = norm.x();
                const float ny = norm.y();
                const float nz = norm.z();

                const auto snormX = static_cast<uint32>(meshopt_quantizeSnorm(nx, 10) + 511) & 0x3FFu;
                const auto snormY = static_cast<uint32>(meshopt_quantizeSnorm(ny, 10) + 511) & 0x3FFu;
                const auto snormZ = static_cast<uint32>(meshopt_quantizeSnorm(nz, 10) + 511) & 0x3FFu;

                result.vertices[idx].normal =
                    snormX | (snormY << 10u) | (snormZ << 20u);
              });
        });

    // TANGENT
    processAttribute(
        asset,
        primitive,
        "TANGENT",
        [&](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          // TODO: need populate container by default if acc.size < result.vertexPos.size()
          
          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec4>(
              ass,
              acc,
              [&](fastgltf::math::fvec4 tang, std::size_t idx)
              {
                const float tx   = tang.x();
                const float ty   = tang.y();
                const float tz   = tang.z();
                const float tsum = std::abs(tx) + std::abs(ty) + std::abs(tz);
                if (tsum < 1e-6f)
                {
                  result.vertices[idx].tangent = 127u | (127u << 8u);
                  return;
                }

                const float tu = tz >= 0.0f
                                   ? tx / tsum
                                   : (1.0f - std::abs(ty / tsum)) * (tx >= 0.0f ? 1.0f : -1.0f);
                const float tv = tz >= 0.0f
                                   ? ty / tsum
                                   : (1.0f - std::abs(tx / tsum)) * (ty >= 0.0f ? 1.0f : -1.0f);

                const auto encU = static_cast<uint32>(meshopt_quantizeSnorm(tu, 8) + 127) & 0xFFu;
                const auto encV = static_cast<uint32>(meshopt_quantizeSnorm(tv, 8) + 127) & 0xFFu;

                result.vertices[idx].tangent = static_cast<uint16>(encU | (encV << 8u));

                result.vertices[idx].normal |=
                    static_cast<uint32>(tang.w() >= 0.0f ? 0u : 1u) << 30u;
              });
        });

    // TEXCOORD_0
    processAttribute(
        asset,
        primitive,
        "TEXCOORD_0",
        [&](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          // TODO: need populate container by default if acc.size < result.vertexPos.size()
          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec2>(
              ass,
              acc,
              [&](fastgltf::math::fvec2 uv, std::size_t idx)
              {
                result.vertices[idx].tu = meshopt_quantizeHalf(uv.x());
                result.vertices[idx].tv = meshopt_quantizeHalf(uv.y());
              });
        });

    return result;
  }

  // TODO: refac this - need loading scene instead single mesh.
  FVector<core::RawMeshData> processAsset(const fastgltf::Asset& asset)
  {
    FVector<core::RawMeshData> resultMeshes;
    for (const auto& mesh : asset.meshes)
      for (const auto& primitive : mesh.primitives)
        resultMeshes.push_back(processPrimitive(asset, primitive));

    return resultMeshes;
  }

  FVector<core::RawMeshData> loadMeshFromGltfFileImpl(const std::filesystem::path& path)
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
  FVector<core::RawMeshData> loadMeshFromGltfFile(FStringView name)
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
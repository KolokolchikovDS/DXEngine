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

  core::EImageEncoding encodingFromMime(fastgltf::MimeType mime)
  {
    switch (mime)
    {
      case fastgltf::MimeType::PNG:
        return core::EImageEncoding::PNG;
      case fastgltf::MimeType::JPEG:
        return core::EImageEncoding::JPEG;
      case fastgltf::MimeType::KTX2:
        return core::EImageEncoding::KTX2;
      case fastgltf::MimeType::DDS:
        return core::EImageEncoding::DDS;
      default:
        return core::EImageEncoding::Unknown;
    }
  }

  core::EImageEncoding encodingFromPath(std::string_view uri)
  {
    if (uri.ends_with(".png"))
      return core::EImageEncoding::PNG;
    if (uri.ends_with(".jpg") || uri.ends_with(".jpeg"))
      return core::EImageEncoding::JPEG;
    if (uri.ends_with(".ktx2"))
      return core::EImageEncoding::KTX2;
    if (uri.ends_with(".dds"))
      return core::EImageEncoding::DDS;
    return core::EImageEncoding::Unknown;
  }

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

  core::RawTextureData extractImage(
      const fastgltf::Asset& asset,
      const fastgltf::Image& image,
      const std::filesystem::path& baseDir)
  {
    core::RawTextureData result;
    result.debugName = FString{image.name.c_str()};

    std::visit(
        fastgltf::visitor{
            [](auto&)
            {
              logWarning("Unsupported image data source");
            },

            [&](const fastgltf::sources::Array& arr)
            {
              result.encodedBytes.assign(arr.bytes.begin(), arr.bytes.end());
              result.encoding = encodingFromMime(arr.mimeType);
            },

            [&](const fastgltf::sources::Vector& vec)
            {
              result.encodedBytes.assign(vec.bytes.begin(), vec.bytes.end());
              result.encoding = encodingFromMime(vec.mimeType);
            },

            [&](const fastgltf::sources::BufferView& view)
            {
              const auto& bufferView = asset.bufferViews[view.bufferViewIndex];
              const auto& buffer     = asset.buffers[bufferView.bufferIndex];

              std::visit(
                  fastgltf::visitor{
                      [](auto&)
                      {
                        logWarning("Unsupported buffer source for image bufferView");
                      },

                      [&](const fastgltf::sources::Array& arr)
                      {
                        const auto* begin = arr.bytes.data() + bufferView.byteOffset;
                        result.encodedBytes.assign(begin, begin + bufferView.byteLength);
                        result.encoding = encodingFromMime(view.mimeType);
                      },

                      [&](const fastgltf::sources::Vector& vec)
                      {
                        const auto* begin = vec.bytes.data() + bufferView.byteOffset;
                        result.encodedBytes.assign(begin, begin + bufferView.byteLength);
                        result.encoding = encodingFromMime(view.mimeType);
                      },
                  },
                  buffer.data);
            },

            [&](const fastgltf::sources::URI& uri)
            {
              assert(uri.fileByteOffset == 0 && "URI byte offset not supported here");
              const auto full = baseDir / std::filesystem::path{std::string_view{uri.uri.path()}};

              result.encodedBytes = core::readFile(full)->toVector();
              result.encoding = encodingFromPath(uri.uri.path());
              if (result.encodedBytes.empty())
                logWarning("Failed to read external image: ", full.string());
            },
        },
        image.data);

    return result;
  }

  core::TextureSlot makeTextureSlot(
      const fastgltf::Optional<fastgltf::TextureInfo>& info,
      const fastgltf::Asset& asset)
  {
    core::TextureSlot slot;
    if (!info.has_value())
      return slot;

    const auto& texture = asset.textures[info->textureIndex];
    if (texture.imageIndex.has_value())
      slot.imageIndex = static_cast<int32>(texture.imageIndex.value());
    slot.uvChannel = static_cast<uint32>(info->texCoordIndex);
    return slot;
  }

  core::RawMaterialData extractMaterial(
      const fastgltf::Asset& asset,
      const fastgltf::Material& mat)
  {
    core::RawMaterialData result;
    result.debugName = FString{mat.name.c_str()};

    const auto& pbr          = mat.pbrData;
    result.baseColor         = makeTextureSlot(pbr.baseColorTexture, asset);
    result.metallicRoughness = makeTextureSlot(pbr.metallicRoughnessTexture, asset);
    result.metallicFactor    = pbr.metallicFactor;
    result.roughnessFactor   = pbr.roughnessFactor;
    result.baseColorFactor   = {pbr.baseColorFactor[0], pbr.baseColorFactor[1],
                              pbr.baseColorFactor[2], pbr.baseColorFactor[3]};

    if (mat.normalTexture.has_value())
    {
      const auto& tex = asset.textures[mat.normalTexture->textureIndex];
      if (tex.imageIndex.has_value())
        result.normal.imageIndex = static_cast<int32>(tex.imageIndex.value());
      result.normal.uvChannel = static_cast<uint32>(mat.normalTexture->texCoordIndex);
    }
    if (mat.occlusionTexture.has_value())
    {
      const auto& tex = asset.textures[mat.occlusionTexture->textureIndex];
      if (tex.imageIndex.has_value())
        result.occlusion.imageIndex = static_cast<int32>(tex.imageIndex.value());
    }

    result.emissive       = makeTextureSlot(mat.emissiveTexture, asset);
    result.emissiveFactor = {mat.emissiveFactor[0], mat.emissiveFactor[1],
                             mat.emissiveFactor[2], 0.0f};

    return result;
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

    if (primitive.materialIndex.has_value())
      result.materialIndex = static_cast<int32>(primitive.materialIndex.value());

    return result;
  }

  core::RawSceneData processAsset(
      const fastgltf::Asset& asset,
      const std::filesystem::path& baseDir)
  {
    core::RawSceneData scene;

    scene.images.reserve(asset.images.size());
    for (const auto& image : asset.images)
      scene.images.push_back(extractImage(asset, image, baseDir));

    scene.materials.reserve(asset.materials.size());
    for (const auto& mat : asset.materials)
      scene.materials.push_back(extractMaterial(asset, mat));

    for (const auto& mesh : asset.meshes)
      for (const auto& primitive : mesh.primitives)
        scene.meshes.push_back(processPrimitive(asset, primitive));

    return scene;
  }

  core::RawSceneData loadMeshFromGltfFileImpl(const std::filesystem::path& path)
  {
    fastgltf::Parser parser{};

    auto data = fastgltf::GltfDataBuffer::FromPath(path);
    if (data.error() != fastgltf::Error::None)
    {
      logError("Failed to load Gltf file");
      return {};
    }

    auto asset = parser.loadGltf(
        data.get(),
        path.parent_path(),
        fastgltf::Options::LoadExternalBuffers | fastgltf::Options::LoadExternalImages | fastgltf::Options::DecomposeNodeMatrices |
        fastgltf::Options::GenerateMeshIndices);

    if (asset.error() != fastgltf::Error::None)
    {
      logError(fastgltf::getErrorMessage(asset.error()));
      return {};
    }

    return processAsset(asset.get(), path);
  }
}

namespace asset
{
  core::RawSceneData loadMeshFromGltfFile(FStringView name)
  {
    const auto meshFolder = core::getDirectoryWithExecutable() / "Resources" / "Meshes" / name;
    if (!core::folderExists(meshFolder))
    {
      logError("Mesh folder not found: ", meshFolder.string());
      return {};
    }

    std::filesystem::path glbCandidate;
    std::filesystem::path gltfCandidate;

    for (const auto& entry : std::filesystem::directory_iterator(meshFolder))
    {
      if (!core::fileExists(entry.path()))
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
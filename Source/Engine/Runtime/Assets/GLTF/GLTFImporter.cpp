module;
#include <fastgltf/core.hpp>
#include <fastgltf/tools.hpp>
#include <fastgltf/types.hpp>
#include <meshoptimizer.h>
#include <mikktspace.h>
#include <oneapi/tbb/parallel_for.h>
#include <Shared/SharedRenderTypes.h>
#include <cassert>
#include <cmath>
#include <vector>
#include <filesystem>
#include <string>
module Engine.Runtime.Assets.GLTFImporter;

import Engine.Foundation.Logger;
import Engine.Foundation.FileSystem;
import Engine.Foundation.Math;
import Engine.Foundation.ScopedTimer;
import Engine.Foundation.StringUtils;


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
      case fastgltf::MimeType::WEBP:
        return core::EImageEncoding::WEBP;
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
    if (uri.ends_with(".tga"))
      return core::EImageEncoding::TGA;
    if (uri.ends_with(".hdr"))
      return core::EImageEncoding::HDR;
    if (uri.ends_with(".webp"))
      return core::EImageEncoding::WEBP;
    return core::EImageEncoding::Unknown;
  }

  bool tryProcessAttribute(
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
        return true;
      }
    }
    return false;
  }

  uint32 encodeNormal(const Vec3& normal)
  {
    const auto snormX = static_cast<uint32>(meshopt_quantizeSnorm(normal.x(), 10) + 511) & 0x3FFu;
    const auto snormY = static_cast<uint32>(meshopt_quantizeSnorm(normal.y(), 10) + 511) & 0x3FFu;
    const auto snormZ = static_cast<uint32>(meshopt_quantizeSnorm(normal.z(), 10) + 511) & 0x3FFu;
    return snormX | (snormY << 10u) | (snormZ << 20u);
  }

  // Area-weighted accumulation: the unnormalized cross product already carries the triangle area.
  FVector<Vec3> accumulateVertexNormals(const FVector<Vec3>& positions, const FVector<uint32>& indices)
  {
    FVector<Vec3> normals(positions.size(), Vec3{0.0f, 0.0f, 0.0f});

    for (size_t idx = 0; idx + 2 < indices.size(); idx += 3)
    {
      const auto& vertex0 = positions[indices[idx + 0]];
      const auto& vertex1 = positions[indices[idx + 1]];
      const auto& vertex2 = positions[indices[idx + 2]];
      const auto faceNormal = (vertex1 - vertex0).cross(vertex2 - vertex0);

      normals[indices[idx + 0]] += faceNormal;
      normals[indices[idx + 1]] += faceNormal;
      normals[indices[idx + 2]] += faceNormal;
    }

    for (auto& normal : normals)
      normal = normal.lengthSq() > 0.0f ? normal.normalize() : Vec3{0.0f, 0.0f, 1.0f};

    return normals;
  }

  FVector<Vec3> computeCornerNormals(const FVector<Vec3>& positions, const FVector<uint32>& indices)
  {
    const auto vertexNormals = accumulateVertexNormals(positions, indices);
    const auto smoothingCos  = MESH_NORMAL_HARD_EDGE_COSINE;

    FVector<Vec3> cornerNormals(indices.size());
    for (size_t idx = 0; idx + 2 < indices.size(); idx += 3)
    {
      const auto& vertex0 = positions[indices[idx + 0]];
      const auto& vertex1 = positions[indices[idx + 1]];
      const auto& vertex2 = positions[indices[idx + 2]];
      const auto faceNormal = (vertex1 - vertex0).cross(vertex2 - vertex0).normalize();

      for (size_t corner = 0; corner < 3; ++corner)
      {
        const auto& smoothed = vertexNormals[indices[idx + corner]];
        const bool isSmooth   = faceNormal.lengthSq() > 0.0f && smoothed.dot(faceNormal) >= smoothingCos;
        cornerNormals[idx + corner] = isSmooth ? smoothed : faceNormal;
      }
    }

    return cornerNormals;
  }

  constexpr float c_minTangentLengthSq     = 1e-8f;
  constexpr float c_tangentRepeatEpsilonSq = 1e-6f;

  uint16 encodeTangent(const Vec3& tangent)
  {
    const float tsum = std::abs(tangent.x()) + std::abs(tangent.y()) + std::abs(tangent.z());
    if (tsum < 1e-6f)
      return static_cast<uint16>(127u | (127u << 8u));

    const float tu  = tangent.z() >= 0.0f ? tangent.x() / tsum
                                          : (1.0f - std::abs(tangent.y() / tsum)) * (tangent.x() >= 0.0f ? 1.0f : -1.0f);
    const float tv  = tangent.z() >= 0.0f ? tangent.y() / tsum
                                          : (1.0f - std::abs(tangent.x() / tsum)) * (tangent.y() >= 0.0f ? 1.0f : -1.0f);
    const auto encU = static_cast<uint32>(meshopt_quantizeSnorm(tu, 8) + 127) & 0xFFu;
    const auto encV = static_cast<uint32>(meshopt_quantizeSnorm(tv, 8) + 127) & 0xFFu;
    return static_cast<uint16>(encU | (encV << 8u));
  }

  void encodeTangentSign(uint32& normal, float sign)
  {
    normal = (normal & ~(1u << 30u)) | static_cast<uint32>(sign >= 0.0f ? 0u : 1u) << 30u;
  }

  // Attribute generation produces per-corner values, so the vertex buffer is rebuilt from the
  // corners and the index buffer is remapped onto it. Shared vertices that end up with identical
  // attributes collapse back into one.
  void replaceVerticesFromCorners(core::RawMeshData& mesh, const FVector<core::RawMeshData::VertexType>& cornerVertices)
  {
    constexpr auto vertexSize = sizeof(core::RawMeshData::VertexType);

    FVector<uint32> remap(cornerVertices.size());
    const size_t uniqueCount = meshopt_generateVertexRemap(
        remap.data(), nullptr, cornerVertices.size(), cornerVertices.data(), cornerVertices.size(), vertexSize);

    FVector<core::RawMeshData::VertexType> uniqueVertices(cornerVertices.size());
    meshopt_remapVertexBuffer(uniqueVertices.data(), cornerVertices.data(), cornerVertices.size(), vertexSize, remap.data());
    uniqueVertices.resize(uniqueCount);

    for (size_t idx = 0; idx < mesh.indices.size(); ++idx)
      mesh.indices[idx] = remap[idx];

    mesh.vertices = std::move(uniqueVertices);
  }

  void applyGeneratedNormals(core::RawMeshData& mesh, const FVector<Vec3>& cornerNormals)
  {
    FVector<core::RawMeshData::VertexType> cornerVertices(mesh.indices.size());
    for (size_t idx = 0; idx < mesh.indices.size(); ++idx)
    {
      auto vertex   = mesh.vertices[mesh.indices[idx]];
      vertex.normal = (vertex.normal & (1u << 30u)) | encodeNormal(cornerNormals[idx]);
      cornerVertices[idx] = vertex;
    }

    replaceVerticesFromCorners(mesh, cornerVertices);
  }

  struct MikkTangentData
  {
    const FVector<Vec3>* positions{};
    const FVector<core::RawMeshData::VertexType>* vertices{};
    const FVector<uint32>* indices{};
    FVector<Vec3>* tangents{};
    FVector<float>* signs{};
  };

  MikkTangentData& mikkData(const SMikkTSpaceContext* context)
  {
    return *static_cast<MikkTangentData*>(context->m_pUserData);
  }

  uint32 mikkVertexIndex(const SMikkTSpaceContext* context, int face, int vert)
  {
    return (*mikkData(context).indices)[static_cast<size_t>(face) * 3 + static_cast<size_t>(vert)];
  }

  int mikkGetNumFaces(const SMikkTSpaceContext* context)
  {
    return static_cast<int>(mikkData(context).indices->size() / 3);
  }

  int mikkGetNumVerticesOfFace(const SMikkTSpaceContext*, const int) { return 3; }

  void mikkGetPosition(const SMikkTSpaceContext* context, float out[], const int face, const int vert)
  {
    const auto& position = (*mikkData(context).positions)[mikkVertexIndex(context, face, vert)];
    out[0] = position.x();
    out[1] = position.y();
    out[2] = position.z();
  }

  void mikkGetNormal(const SMikkTSpaceContext* context, float out[], const int face, const int vert)
  {
    const auto& vertex = (*mikkData(context).vertices)[mikkVertexIndex(context, face, vert)];
    out[0]             = static_cast<float>(static_cast<int>(vertex.normal & 1023) - 511) / 511.0f;
    out[1]             = static_cast<float>(static_cast<int>((vertex.normal >> 10) & 1023) - 511) / 511.0f;
    out[2]             = static_cast<float>(static_cast<int>((vertex.normal >> 20) & 1023) - 511) / 511.0f;
  }

  void mikkGetTexCoord(const SMikkTSpaceContext* context, float out[], const int face, const int vert)
  {
    const auto& vertex = (*mikkData(context).vertices)[mikkVertexIndex(context, face, vert)];
    out[0]             = meshopt_dequantizeHalf(vertex.tu);
    out[1]             = meshopt_dequantizeHalf(vertex.tv);
  }

  void mikkSetTSpaceBasic(
      const SMikkTSpaceContext* context,
      const float tangent[],
      const float sign,
      const int face,
      const int vert)
  {
    const auto& data  = mikkData(context);
    const auto corner = static_cast<size_t>(face) * 3 + static_cast<size_t>(vert);
    (*data.tangents)[corner] = Vec3{tangent[0], tangent[1], tangent[2]};
    (*data.signs)[corner]    = sign;
  }

  bool applyGeneratedTangents(core::RawMeshData& mesh)
  {
    FVector<Vec3> positions(mesh.vertices.size());
    for (size_t idx = 0; idx < mesh.vertices.size(); ++idx)
      positions[idx] = Vec3{
          meshopt_dequantizeHalf(mesh.vertices[idx].x),
          meshopt_dequantizeHalf(mesh.vertices[idx].y),
          meshopt_dequantizeHalf(mesh.vertices[idx].z)};

    FVector<Vec3> tangents(mesh.indices.size(), Vec3{0.0f, 0.0f, 0.0f});
    FVector<float> signs(mesh.indices.size(), 1.0f);

    MikkTangentData data{&positions, &mesh.vertices, &mesh.indices, &tangents, &signs};
    SMikkTSpaceInterface interface{
        &mikkGetNumFaces, &mikkGetNumVerticesOfFace, &mikkGetPosition, &mikkGetNormal, &mikkGetTexCoord,
        &mikkSetTSpaceBasic, nullptr};
    const SMikkTSpaceContext context{&interface, &data};

    if (genTangSpaceDefault(&context) == 0)
      return false;

    FVector<core::RawMeshData::VertexType> cornerVertices(mesh.indices.size());
    for (size_t idx = 0; idx < mesh.indices.size(); ++idx)
    {
      auto vertex    = mesh.vertices[mesh.indices[idx]];
      vertex.tangent = encodeTangent(tangents[idx]);
      encodeTangentSign(vertex.normal, signs[idx]);
      cornerVertices[idx] = vertex;
    }

    replaceVerticesFromCorners(mesh, cornerVertices);
    return true;
  }

  constexpr size_t c_fingerprintWindowBytes = 4096;

  uint64 mixBytes(uint64 hash, const void* data, size_t size)
  {
    const auto* bytes = static_cast<const std::byte*>(data);
    for (size_t idx = 0; idx < size; ++idx)
    {
      hash ^= static_cast<uint64>(bytes[idx]);
      hash *= 1099511628211ull;
    }
    return hash;
  }

  // Sampled windows instead of a full pass: this is a content cache key, not a checksum.
  uint64 imageFingerprint(const FVector<std::byte>& bytes)
  {
    uint64 hash = 1469598103934665603ull;

    const size_t size = bytes.size();
    hash              = mixBytes(hash, &size, sizeof(size));
    if (size == 0)
      return hash;

    const size_t window = std::min(c_fingerprintWindowBytes, size);
    hash                = mixBytes(hash, bytes.data(), window);
    hash                = mixBytes(hash, bytes.data() + (size - window) / 2, window);
    if (size > window * 2)
      hash = mixBytes(hash, bytes.data() + size - window, window);

    return hash;
  }

  void clearTextureSlots(core::RawMaterialData& material)
  {
    material.baseColor         = core::TextureSlot{};
    material.metallicRoughness = core::TextureSlot{};
    material.normal            = core::TextureSlot{};
    material.occlusion         = core::TextureSlot{};
    material.emissive          = core::TextureSlot{};
    material.specular          = core::TextureSlot{};
    material.specularColor     = core::TextureSlot{};
  }

  bool matchesSignature(const std::byte* data, std::initializer_list<uint8> signature)
  {
    size_t idx = 0;
    for (const auto value : signature)
    {
      if (data[idx] != static_cast<std::byte>(value))
        return false;
      ++idx;
    }
    return true;
  }

  core::EImageEncoding detectEncodingFromBytes(const FVector<std::byte>& bytes)
  {
    const auto* data = bytes.data();
    const auto size  = bytes.size();

    if (size >= 8)
    {
      if (matchesSignature(data, {0x89, 'P', 'N', 'G'}))
        return core::EImageEncoding::PNG;
      if (matchesSignature(data, {0xFF, 0xD8, 0xFF}))
        return core::EImageEncoding::JPEG;
      if (matchesSignature(data, {0xAB, 'K', 'T', 'X'}))
        return core::EImageEncoding::KTX2;
      if (matchesSignature(data, {'D', 'D', 'S', ' '}))
        return core::EImageEncoding::DDS;
      if (matchesSignature(data, {'#', '?'}))
        return core::EImageEncoding::HDR;
    }

    if (size >= 12 && matchesSignature(data, {'R', 'I', 'F', 'F'}) && matchesSignature(data + 8, {'W', 'E', 'B', 'P'}))
      return core::EImageEncoding::WEBP;

    if (size >= 18 && matchesSignature(data + size - 18, {'T', 'R', 'U', 'E', 'V', 'I', 'S', 'I', 'O', 'N', '-', 'X', 'F', 'I', 'L', 'E'}))
      return core::EImageEncoding::TGA;

    return core::EImageEncoding::Unknown;
  }

  FString imageDebugName(const fastgltf::Image& image, size_t imageIndex)
  {
    if (!image.name.empty())
      return FString{image.name.c_str()};

    return std::visit(
        fastgltf::visitor{
            [&](const fastgltf::sources::URI& uri)
            { return FString{std::filesystem::path{std::string_view{uri.uri.path()}}.filename().string()}; },
            [&](const auto&) { return FString{"image "} + utils::toString(imageIndex); },
        },
        image.data);
  }

  core::RawTextureData extractImage(
      const fastgltf::Asset& asset,
      const fastgltf::Image& image,
      size_t imageIndex,
      const std::filesystem::path& baseDir)
  {
    core::RawTextureData result;
    result.debugName = imageDebugName(image, imageIndex);

    std::visit(
        fastgltf::visitor{
            [](auto&) { logWarning("Unsupported image data source"); },
            [&](const fastgltf::sources::Array& arr)
            {
              result.encodedBytes.assign(arr.bytes.begin(), arr.bytes.end());
              result.encoding = encodingFromMime(arr.mimeType);
              if (result.encoding == core::EImageEncoding::Unknown)
                result.encoding = detectEncodingFromBytes(result.encodedBytes);
            },
            [&](const fastgltf::sources::Vector& vec)
            {
              result.encodedBytes.assign(vec.bytes.begin(), vec.bytes.end());
              result.encoding = encodingFromMime(vec.mimeType);
              if (result.encoding == core::EImageEncoding::Unknown)
                result.encoding = detectEncodingFromBytes(result.encodedBytes);
            },
            [&](const fastgltf::sources::BufferView& view)
            {
              const auto& bufferView = asset.bufferViews[view.bufferViewIndex];
              const auto& buffer     = asset.buffers[bufferView.bufferIndex];
              std::visit(
                  fastgltf::visitor{
                      [](auto&) { logWarning("Unsupported buffer source for image bufferView"); },
                      [&](const fastgltf::sources::Array& arr)
                      {
                        const auto* begin = arr.bytes.data() + bufferView.byteOffset;
                        result.encodedBytes.assign(begin, begin + bufferView.byteLength);
                        result.encoding = encodingFromMime(view.mimeType);
                        if (result.encoding == core::EImageEncoding::Unknown)
                          result.encoding = detectEncodingFromBytes(result.encodedBytes);
                      },
                      [&](const fastgltf::sources::Vector& vec)
                      {
                        const auto* begin = vec.bytes.data() + bufferView.byteOffset;
                        result.encodedBytes.assign(begin, begin + bufferView.byteLength);
                        result.encoding = encodingFromMime(view.mimeType);
                        if (result.encoding == core::EImageEncoding::Unknown)
                          result.encoding = detectEncodingFromBytes(result.encodedBytes);
                      },
                  },
                  buffer.data);
            },
            [&](const fastgltf::sources::URI& uri)
            {
              assert(uri.fileByteOffset == 0 && "URI byte offset not supported here");
              const auto full = baseDir / std::filesystem::path{std::string_view{uri.uri.path()}};
              std::error_code existsError;
              if (std::filesystem::is_regular_file(full, existsError))
              {
                if (auto blob = core::readFile(full))
                  result.encodedBytes = blob->toVector();
              }
              result.encoding = encodingFromPath(uri.uri.path());
              if (result.encoding == core::EImageEncoding::Unknown)
                result.encoding = detectEncodingFromBytes(result.encodedBytes);
            },
        },
        image.data);

    result.contentHash = imageFingerprint(result.encodedBytes);

    return result;
  }

  int32 resolveTextureImageIndex(const fastgltf::Texture& texture)
  {
    if (texture.ddsImageIndex.has_value())
      return static_cast<int32>(texture.ddsImageIndex.value());
    if (texture.imageIndex.has_value())
      return static_cast<int32>(texture.imageIndex.value());
    return -1;
  }

  uint32 resolveUvChannel(const fastgltf::TextureInfo& info, std::string_view debugName)
  {
    uint32 channel = static_cast<uint32>(info.texCoordIndex);
    if (info.transform && info.transform->texCoordIndex.has_value())
      channel = static_cast<uint32>(*info.transform->texCoordIndex);
    // Only TEXCOORD_0/1 reach the GPU vertex format; higher sets fall back to 0.
    if (channel > 1)
    {
      logWarning("Texture uses unsupported texCoord ", channel, ", falling back to 0: ", debugName);
      channel = 0;
    }
    return channel;
  }

  void fillTextureSlot(core::TextureSlot& slot, const fastgltf::TextureInfo& info, const fastgltf::Asset& asset, std::string_view debugName)
  {
    const auto& texture = asset.textures[info.textureIndex];
    slot.imageIndex     = resolveTextureImageIndex(texture);
    slot.uvChannel      = resolveUvChannel(info, debugName);
    if (texture.samplerIndex.has_value())
      slot.samplerIndex = static_cast<int32>(*texture.samplerIndex);
    if (info.transform)
    {
      slot.hasTransform = true;
      slot.uvOffset     = {info.transform->uvOffset[0], info.transform->uvOffset[1]};
      slot.uvScale      = {info.transform->uvScale[0], info.transform->uvScale[1]};
      slot.uvRotation   = info.transform->rotation;
    }
  }

  core::TextureSlot makeTextureSlot(
      const fastgltf::Optional<fastgltf::TextureInfo>& info,
      const fastgltf::Asset& asset,
      std::string_view debugName = {})
  {
    core::TextureSlot slot;
    if (!info.has_value())
      return slot;

    fillTextureSlot(slot, *info, asset, debugName);
    return slot;
  }

  core::RawMaterialData extractMaterial(const fastgltf::Asset& asset, const fastgltf::Material& mat)
  {
    core::RawMaterialData result;
    result.debugName = FString{mat.name.c_str()};

    const auto& pbr          = mat.pbrData;
    result.baseColor         = makeTextureSlot(pbr.baseColorTexture, asset, result.debugName);
    result.metallicRoughness = makeTextureSlot(pbr.metallicRoughnessTexture, asset, result.debugName);
    result.metallicFactor    = pbr.metallicFactor;
    result.roughnessFactor   = pbr.roughnessFactor;
    result.baseColorFactor   = {pbr.baseColorFactor[0], pbr.baseColorFactor[1],
                                pbr.baseColorFactor[2], pbr.baseColorFactor[3]};

    result.doubleSided = mat.doubleSided;
    result.unlit       = mat.unlit;
    result.ior         = mat.ior;
    result.emissiveStrength = mat.emissiveStrength;

    if (mat.specular)
    {
      result.specularFactor      = mat.specular->specularFactor;
      result.specularColorFactor = {mat.specular->specularColorFactor[0], mat.specular->specularColorFactor[1],
                                    mat.specular->specularColorFactor[2]};
      if (mat.specular->specularTexture.has_value())
        fillTextureSlot(result.specular, *mat.specular->specularTexture, asset, result.debugName);
      if (mat.specular->specularColorTexture.has_value())
        fillTextureSlot(result.specularColor, *mat.specular->specularColorTexture, asset, result.debugName);
    }

    if (mat.specularGlossiness)
    {
      const auto& specGloss = *mat.specularGlossiness;
      result.hasSpecGloss = true;
      if (result.baseColor.imageIndex < 0)
      {
        result.baseColor       = makeTextureSlot(specGloss.diffuseTexture, asset);
        result.baseColorFactor = {specGloss.diffuseFactor[0], specGloss.diffuseFactor[1],
                                  specGloss.diffuseFactor[2], specGloss.diffuseFactor[3]};
      }
      result.metallicRoughness = makeTextureSlot(specGloss.specularGlossinessTexture, asset);
      result.metallicFactor    = 0.0f;
      result.roughnessFactor   = 1.0f - specGloss.glossinessFactor;
    }

    if (mat.normalTexture.has_value())
    {
      fillTextureSlot(result.normal, *mat.normalTexture, asset, result.debugName);
      result.normalScale = mat.normalTexture->scale;
    }
    if (mat.occlusionTexture.has_value())
    {
      fillTextureSlot(result.occlusion, *mat.occlusionTexture, asset, result.debugName);
      result.occlusionStrength = mat.occlusionTexture->strength;
    }

    result.emissive       = makeTextureSlot(mat.emissiveTexture, asset, result.debugName);
    result.emissiveFactor = {mat.emissiveFactor[0], mat.emissiveFactor[1],
                             mat.emissiveFactor[2], 0.0f};

    if (mat.sheen)
    {
      const auto& sheen = *mat.sheen;
      result.sheenColorFactor     = {sheen.sheenColorFactor[0], sheen.sheenColorFactor[1], sheen.sheenColorFactor[2]};
      result.sheenRoughnessFactor = sheen.sheenRoughnessFactor;
      if (sheen.sheenColorTexture.has_value())
        fillTextureSlot(result.sheenColor, *sheen.sheenColorTexture, asset, result.debugName);
      if (sheen.sheenRoughnessTexture.has_value())
        fillTextureSlot(result.sheenRoughness, *sheen.sheenRoughnessTexture, asset, result.debugName);
    }
    if (mat.iridescence)
      logWarning("KHR_materials_iridescence is not supported and will be ignored: ", result.debugName);
    if (mat.anisotropy)
    {
      const auto& anisotropy = *mat.anisotropy;
      result.anisotropyStrength = anisotropy.anisotropyStrength;
      result.anisotropyRotation = anisotropy.anisotropyRotation;
      if (anisotropy.anisotropyTexture.has_value())
        fillTextureSlot(result.anisotropy, *anisotropy.anisotropyTexture, asset, result.debugName);
    }
    if (mat.dispersion != 0.0f)
      logWarning("KHR_materials_dispersion is not supported and will be ignored: ", result.debugName);
    if (mat.diffuseTransmission)
      logWarning("KHR_materials_diffuse_transmission is not supported and will be ignored: ", result.debugName);
    if (mat.packedNormalMetallicRoughnessTexture.has_value() || mat.packedOcclusionRoughnessMetallicTextures)
      logWarning("MSFT packing extensions are not supported and will be ignored: ", result.debugName);

    // KHR_materials_transmission: the transmissive layer is shaded (the environment is sampled through
    // the surface), so the material stays opaque unless it uses alpha as coverage of its own.
    if (mat.transmission)
    {
      result.transmissionFactor = mat.transmission->transmissionFactor;
      if (mat.transmission->transmissionTexture.has_value())
        fillTextureSlot(result.transmission, *mat.transmission->transmissionTexture, asset, result.debugName);
    }

    // KHR_materials_volume: a non-zero thickness turns the surface into a volume boundary that
    // refracts and absorbs; the spec's +Infinity attenuation distance absorbs nothing and stays at
    // the default.
    if (mat.volume)
    {
      result.thicknessFactor  = mat.volume->thicknessFactor;
      result.attenuationColor = {mat.volume->attenuationColor[0], mat.volume->attenuationColor[1], mat.volume->attenuationColor[2]};
      if (std::isfinite(mat.volume->attenuationDistance))
        result.attenuationDistance = mat.volume->attenuationDistance;
      if (mat.volume->thicknessTexture.has_value())
        fillTextureSlot(result.thickness, *mat.volume->thicknessTexture, asset, result.debugName);
    }

    // KHR_materials_clearcoat: a dielectric coat (fixed F0 of 0.04) over the base material. Intensity
    // and roughness come as separate images reading the red and green channels, the coat may carry its
    // own normal map.
    if (mat.clearcoat)
    {
      result.clearcoatFactor          = mat.clearcoat->clearcoatFactor;
      result.clearcoatRoughnessFactor = mat.clearcoat->clearcoatRoughnessFactor;
      if (mat.clearcoat->clearcoatTexture.has_value())
        fillTextureSlot(result.clearcoat, *mat.clearcoat->clearcoatTexture, asset, result.debugName);
      if (mat.clearcoat->clearcoatRoughnessTexture.has_value())
        fillTextureSlot(result.clearcoatRoughness, *mat.clearcoat->clearcoatRoughnessTexture, asset, result.debugName);
      if (mat.clearcoat->clearcoatNormalTexture.has_value())
      {
        fillTextureSlot(result.clearcoatNormal, *mat.clearcoat->clearcoatNormalTexture, asset, result.debugName);
        result.clearcoatNormalScale = mat.clearcoat->clearcoatNormalTexture->scale;
      }
    }

    switch (mat.alphaMode)
    {
      case fastgltf::AlphaMode::Mask: result.alphaMode = core::EAlphaMode::Mask; break;
      case fastgltf::AlphaMode::Blend: result.alphaMode = core::EAlphaMode::Blend; break;
      default: break;
    }
    if (result.alphaMode == core::EAlphaMode::Opaque && result.baseColorFactor.w() < 1.0f)
      result.alphaMode = core::EAlphaMode::Blend;

    result.alphaCutoff = mat.alphaCutoff;

    return result;
  }

  struct PrimitiveStats
  {
    bool missingNormal{false};
    bool missingTangent{false};
    bool missingTexCoord0{false};
    bool missingTexCoord1{false};
    bool hasColor{false};
    bool hasSkinning{false};
    bool hasMorphTargets{false};
    // Reported by the caller instead of logged here: the primitives are processed in parallel and the
    // logger keeps one formatter per manager, so a log line from inside would race.
    bool invalid{false};
    bool tangentSpaceFailed{false};
  };

  // glTF is right-handed (an asset's front faces +Z, cameras look down -Z); the engine renders
  // left-handed (+Z forward). Importing the data as-is would view the world mirrored, so every
  // position and direction is mirrored through the XY plane here.
  Vec3 toLeftHandedSpace(const Vec3& vector)
  {
    return Vec3{vector.x(), vector.y(), -vector.z()};
  }

  Vec3 toLeftHandedSpace(const fastgltf::math::fvec3& vector)
  {
    return Vec3{vector.x(), vector.y(), -vector.z()};
  }

  Vec3 toLeftHandedSpace(const fastgltf::math::fvec4& vector)
  {
    return Vec3{vector.x(), vector.y(), -vector.z()};
  }

  Quat toLeftHandedSpace(const Quat& rotation)
  {
    return Quat{-rotation.x(), -rotation.y(), rotation.z(), rotation.w()};
  }

  Quat toLeftHandedSpace(const fastgltf::math::fquat& rotation)
  {
    return Quat{-rotation.x(), -rotation.y(), rotation.z(), rotation.w()};
  }

  // The mirror inverts the orientation of every triangle; reversing the winding keeps front
  // faces front for the renderer's culling and facing tests.
  void reverseTriangleWinding(FVector<uint32>& indices)
  {
    for (size_t idx = 0; idx + 2 < indices.size(); idx += 3)
    {
      const auto third    = indices[idx + 2];
      indices[idx + 2]    = indices[idx + 1];
      indices[idx + 1]    = third;
    }
  }

  core::RawMeshData processPrimitive(
      const fastgltf::Asset& asset,
      const fastgltf::Primitive& primitive,
      int32 meshIndex,
      PrimitiveStats& stats)
  {
    core::RawMeshData result;
    result.meshIndex = meshIndex;

    FVector<Vec3> positions;

    if (primitive.indicesAccessor.has_value())
    {
      const auto& accessor = asset.accessors[primitive.indicesAccessor.value()];
      result.indices.resize(accessor.count);
      fastgltf::copyFromAccessor<uint32>(asset, accessor, result.indices.data());
      reverseTriangleWinding(result.indices);
    }

    const bool hasPositions = tryProcessAttribute(
        asset,
        primitive,
        "POSITION",
        [&](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          result.vertices.resize(acc.count);
          positions.resize(acc.count);
          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
              ass,
              acc,
              [&](fastgltf::math::fvec3 pos, std::size_t idx)
              {
                const auto position    = toLeftHandedSpace(pos);
                positions[idx]         = position;
                result.vertices[idx].x = meshopt_quantizeHalf(position.x());
                result.vertices[idx].y = meshopt_quantizeHalf(position.y());
                result.vertices[idx].z = meshopt_quantizeHalf(position.z());
              });
        });

    if (!hasPositions)
    {
      stats.invalid = true;
      return {};
    }

    stats.missingNormal = !tryProcessAttribute(
        asset,
        primitive,
        "NORMAL",
        [&](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec3>(
              ass,
              acc,
              [&](fastgltf::math::fvec3 norm, std::size_t idx)
              {
                result.vertices[idx].normal = encodeNormal(toLeftHandedSpace(norm));
              });
        });

    // Placeholder tangent data is no tangent data: an exporter that never computed a tangent frame for a
    // mesh either leaves zero length directions behind or stamps one identical direction over the whole
    // mesh (the street assets carry (0, 0, -1) on a quarter of their vertices). A frame regenerated from
    // the positions, the normals and the UVs belongs to the surface, the stamped one does not.
    bool tangentsArePlaceholders = false;
    bool tangentsVary            = false;
    bool firstTangentSeen        = false;
    Vec3 firstTangent{};
    stats.missingTangent = !tryProcessAttribute(
        asset,
        primitive,
        "TANGENT",
        [&](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec4>(
              ass,
              acc,
              [&](fastgltf::math::fvec4 tang, std::size_t idx)
              {
                const auto tangent = toLeftHandedSpace(tang);
                if (tangent.lengthSq() < c_minTangentLengthSq)
                  tangentsArePlaceholders = true;
                else if (!firstTangentSeen)
                {
                  firstTangent     = tangent;
                  firstTangentSeen = true;
                }
                else if ((tangent - firstTangent).lengthSq() > c_tangentRepeatEpsilonSq)
                  tangentsVary = true;
                result.vertices[idx].tangent = encodeTangent(tangent);
                // A mirrored tangent frame flips the bitangent sign (B = cross(N, T) * w).
                encodeTangentSign(result.vertices[idx].normal, -tang.w());
              });
        });

    stats.missingTexCoord0 = !tryProcessAttribute(
        asset,
        primitive,
        "TEXCOORD_0",
        [&](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec2>(
              ass,
              acc,
              [&](fastgltf::math::fvec2 uv, std::size_t idx)
              {
                result.vertices[idx].tu = meshopt_quantizeHalf(uv.x());
                result.vertices[idx].tv = meshopt_quantizeHalf(uv.y());
              });
        });

    stats.missingTexCoord1 = !tryProcessAttribute(
        asset,
        primitive,
        "TEXCOORD_1",
        [&](const fastgltf::Asset& ass, const fastgltf::Accessor& acc)
        {
          fastgltf::iterateAccessorWithIndex<fastgltf::math::fvec2>(
              ass,
              acc,
              [&](fastgltf::math::fvec2 uv, std::size_t idx)
              {
                result.vertices[idx].tu1 = meshopt_quantizeHalf(uv.x());
                result.vertices[idx].tv1 = meshopt_quantizeHalf(uv.y());
              });
        });

    // Placeholder tangent data is no tangent data: zero length directions, or one direction repeated
    // over the whole mesh, describe no surface, so the tangent space is regenerated from the geometry.
    if (tangentsArePlaceholders || !tangentsVary)
      stats.missingTangent = true;

    if (stats.missingNormal && positions.size() == result.vertices.size() && !result.indices.empty())
      applyGeneratedNormals(result, computeCornerNormals(positions, result.indices));

    if (stats.missingTangent && !stats.missingTexCoord0 && !result.indices.empty())
      stats.tangentSpaceFailed = !applyGeneratedTangents(result);

    stats.hasColor        = primitive.findAttribute("COLOR_0") != primitive.attributes.end();
    stats.hasSkinning     = primitive.findAttribute("JOINTS_0") != primitive.attributes.end() ||
                            primitive.findAttribute("WEIGHTS_0") != primitive.attributes.end();
    stats.hasMorphTargets = !primitive.targets.empty();

    if (primitive.materialIndex.has_value())
      result.materialIdx = static_cast<int32>(primitive.materialIndex.value());

    return result;
  }

  Matrix nodeTransform(const fastgltf::Node& node)
  {
    Matrix res;

    std::visit(
        fastgltf::visitor{
            [&](const fastgltf::TRS& trs)
            {
              const Vec3 translation{trs.translation[0], trs.translation[1], trs.translation[2]};
              const Quat rotation{trs.rotation[0], trs.rotation[1], trs.rotation[2], trs.rotation[3]};
              const Vec3 scale{trs.scale[0], trs.scale[1], trs.scale[2]};
              res = createWorldMatrixTRS(toLeftHandedSpace(translation), toLeftHandedSpace(rotation), scale);
            },

            [&](const fastgltf::math::fmat4x4& matrix)
            {
              fastgltf::math::fvec3 scale;
              fastgltf::math::fquat rotation;
              fastgltf::math::fvec3 translation;
              fastgltf::math::decomposeTransformMatrix(matrix, scale, rotation, translation);

              res = createWorldMatrixTRS(
                  toLeftHandedSpace(translation),
                  toLeftHandedSpace(rotation),
                  Vec3{scale[0], scale[1], scale[2]});
            }},
        node.transform);

    return res;
  }

  core::ELightType lightType(fastgltf::LightType type)
  {
    switch (type)
    {
      case fastgltf::LightType::Directional:
        return core::ELightType::Directional;
      case fastgltf::LightType::Spot:
        return core::ELightType::Spot;
      default:
        return core::ELightType::Point;
    }
  }

  void processNodes(const fastgltf::Asset& asset, core::RawSceneData& scene)
  {
    scene.nodes.reserve(asset.nodes.size());
    for (const auto& node : asset.nodes)
    {
      core::RawNode raw;
      raw.debugName      = FString{node.name.c_str()};
      raw.localTransform = nodeTransform(node);
      raw.meshIndex      = node.meshIndex.has_value() ? static_cast<int32>(node.meshIndex.value()) : -1;
      raw.cameraIndex    = node.cameraIndex.has_value() ? static_cast<int32>(node.cameraIndex.value()) : -1;
      raw.lightIndex     = node.lightIndex.has_value() ? static_cast<int32>(node.lightIndex.value()) : -1;
      scene.nodes.push_back(std::move(raw));
    }

    for (int32 parent = 0; parent < static_cast<int32>(asset.nodes.size()); ++parent)
      for (const auto child : asset.nodes[static_cast<size_t>(parent)].children)
        scene.nodes[child].parentIndex = parent;
  }

  void processCameras(const fastgltf::Asset& asset, core::RawSceneData& scene)
  {
    scene.cameras.reserve(asset.cameras.size());
    for (const auto& cam : asset.cameras)
    {
      core::RawCamera raw;
      raw.debugName = FString{cam.name.c_str()};
      if (const auto* persp = std::get_if<fastgltf::Camera::Perspective>(&cam.camera))
      {
        raw.isPerspective = true;
        raw.yfov          = persp->yfov;
        raw.aspect        = persp->aspectRatio.value_or(0.0f);
        raw.znear         = persp->znear;
        raw.zfar          = persp->zfar.value_or(1000.0f);
      }
      else if (const auto* ortho = std::get_if<fastgltf::Camera::Orthographic>(&cam.camera))
      {
        raw.isPerspective = false;
        raw.znear         = ortho->znear;
        raw.zfar          = ortho->zfar;
      }
      scene.cameras.push_back(std::move(raw));
    }
  }

  core::ESamplerMagFilter importMagFilter(const fastgltf::Optional<fastgltf::Filter>& filter)
  {
    if (filter.has_value() && filter.value() == fastgltf::Filter::Nearest)
      return core::ESamplerMagFilter::Nearest;
    return core::ESamplerMagFilter::Linear;
  }

  core::ESamplerMinFilter importMinFilter(const fastgltf::Optional<fastgltf::Filter>& filter)
  {
    if (!filter.has_value())
      return core::ESamplerMinFilter::LinearMipmapLinear;
    switch (filter.value())
    {
      case fastgltf::Filter::Nearest: return core::ESamplerMinFilter::Nearest;
      case fastgltf::Filter::Linear: return core::ESamplerMinFilter::Linear;
      case fastgltf::Filter::NearestMipMapNearest: return core::ESamplerMinFilter::NearestMipmapNearest;
      case fastgltf::Filter::LinearMipMapNearest: return core::ESamplerMinFilter::LinearMipmapNearest;
      case fastgltf::Filter::NearestMipMapLinear: return core::ESamplerMinFilter::NearestMipmapLinear;
      default: return core::ESamplerMinFilter::LinearMipmapLinear;
    }
  }

  core::ESamplerWrap importWrap(fastgltf::Wrap wrap)
  {
    switch (wrap)
    {
      case fastgltf::Wrap::ClampToEdge: return core::ESamplerWrap::Clamp;
      case fastgltf::Wrap::MirroredRepeat: return core::ESamplerWrap::Mirror;
      default: return core::ESamplerWrap::Repeat;
    }
  }

  void processSamplers(const fastgltf::Asset& asset, core::RawSceneData& scene)
  {
    scene.samplers.reserve(asset.samplers.size());
    for (const auto& sampler : asset.samplers)
    {
      core::RawSamplerData raw;
      raw.magFilter = importMagFilter(sampler.magFilter);
      raw.minFilter = importMinFilter(sampler.minFilter);
      raw.wrapS     = importWrap(sampler.wrapS);
      raw.wrapT     = importWrap(sampler.wrapT);
      scene.samplers.push_back(raw);
    }
  }

  void processLights(const fastgltf::Asset& asset, core::RawSceneData& scene)
  {
    scene.lights.reserve(asset.lights.size());
    for (const auto& light : asset.lights)
    {
      core::RawLight raw;
      raw.debugName      = FString{light.name.c_str()};
      raw.type           = lightType(light.type);
      raw.color          = {light.color[0], light.color[1], light.color[2]};
      raw.intensity      = light.intensity;
      raw.range          = light.range.value_or(0.0f);
      raw.innerConeAngle = light.innerConeAngle.value_or(0.0f);
      raw.outerConeAngle = light.outerConeAngle.value_or(0.0f);
      scene.lights.push_back(std::move(raw));
    }
  }

  FVector<int32> sceneRootNodes(const fastgltf::Asset& asset)
  {
    FVector<int32> roots;
    if (asset.defaultScene.has_value() && asset.defaultScene.value() < asset.scenes.size())
    {
      const auto& scene = asset.scenes[asset.defaultScene.value()];
      roots.reserve(scene.nodeIndices.size());
      for (const auto nodeIndex : scene.nodeIndices)
        roots.push_back(static_cast<int32>(nodeIndex));
      return roots;
    }

    FVector<uint8> hasParent(asset.nodes.size(), 0);
    for (const auto& node : asset.nodes)
      for (const auto child : node.children)
        hasParent[child] = 1;
    for (size_t idx = 0; idx < asset.nodes.size(); ++idx)
      if (!hasParent[idx])
        roots.push_back(static_cast<int32>(idx));
    return roots;
  }

  void markReachable(const fastgltf::Asset& asset, FVector<uint8>& reachable, int32 nodeIndex)
  {
    reachable[static_cast<size_t>(nodeIndex)] = 1;
    for (const auto child : asset.nodes[static_cast<size_t>(nodeIndex)].children)
      markReachable(asset, reachable, static_cast<int32>(child));
  }

  void filterNodesToScene(const fastgltf::Asset& asset, core::RawSceneData& scene, const FVector<int32>& roots)
  {
    FVector<uint8> reachable(asset.nodes.size(), 0);
    for (const auto root : roots)
      markReachable(asset, reachable, root);

    FVector<int32> remap(asset.nodes.size(), -1);
    FVector<core::RawNode> filtered;
    filtered.reserve(scene.nodes.size());
    for (size_t idx = 0; idx < scene.nodes.size(); ++idx)
    {
      if (!reachable[idx])
        continue;
      remap[idx] = static_cast<int32>(filtered.size());
      filtered.push_back(std::move(scene.nodes[idx]));
    }

    for (auto& node : filtered)
      if (node.parentIndex >= 0)
        node.parentIndex = remap[static_cast<size_t>(node.parentIndex)];

    scene.nodes = std::move(filtered);
    scene.rootNodes.reserve(roots.size());
    for (const auto root : roots)
      if (reachable[static_cast<size_t>(root)])
        scene.rootNodes.push_back(remap[static_cast<size_t>(root)]);
  }

  core::RawSceneData processAsset(const fastgltf::Asset& asset, const std::filesystem::path& baseDir)
  {
    core::RawSceneData scene;

    {
      const core::CScopedTimer timer{"gltf images"};
      scene.images.reserve(asset.images.size());
      for (size_t imageIndex = 0; imageIndex < asset.images.size(); ++imageIndex)
        scene.images.push_back(extractImage(asset, asset.images[imageIndex], imageIndex, baseDir));
    }

    const auto unreadableImages = static_cast<size_t>(std::count_if(
        scene.images.begin(),
        scene.images.end(),
        [](const core::RawTextureData& image) { return image.encodedBytes.empty(); }));
    if (unreadableImages > 0)
      logInfo("Unreadable images: ", unreadableImages, " of ", scene.images.size());

    processSamplers(asset, scene);

    scene.materials.reserve(asset.materials.size());
    for (const auto& mat : asset.materials)
      scene.materials.push_back(extractMaterial(asset, mat));

    size_t generatedNormalCount  = 0;
    size_t generatedTangentCount = 0;
    size_t missingTexCoord1Count = 0;
    size_t colorCount            = 0;
    size_t skinningCount         = 0;
    size_t morphTargetCount      = 0;
    size_t skippedPrimitiveCount = 0;
    size_t disabledTextureCount  = 0;
    size_t invalidPrimitiveCount   = 0;
    size_t failedTangentSpaceCount = 0;
    FVector<int32> materialVariants(scene.materials.size(), -1);

    // Every primitive is independent: the attribute decode, the tangent space generation (the bulk of a
    // load) and the corner rebuild all work on the primitive's own buffers, so the whole set runs across
    // the pool, the same way the meshlet building after it does. The results are merged in the source
    // order below, which keeps the scene's mesh order - and with it each node's mesh range - identical
    // to a sequential run. Nothing logs from inside: the logger keeps one formatter per manager.
    struct PrimitiveRef
    {
      size_t meshIdx      = 0;
      size_t primitiveIdx = 0;
    };
    struct ProcessedPrimitive
    {
      core::RawMeshData mesh;
      PrimitiveStats stats;
    };

    FVector<PrimitiveRef> primitiveRefs;
    for (size_t meshIdx = 0; meshIdx < asset.meshes.size(); ++meshIdx)
    {
      const auto& primitives = asset.meshes[meshIdx].primitives;
      for (size_t primitiveIdx = 0; primitiveIdx < primitives.size(); ++primitiveIdx)
      {
        // The meshlet pipeline only draws triangle lists; points/lines/fans/strips are skipped.
        if (primitives[primitiveIdx].type != fastgltf::PrimitiveType::Triangles)
        {
          ++skippedPrimitiveCount;
          continue;
        }

        primitiveRefs.push_back(PrimitiveRef{meshIdx, primitiveIdx});
      }
    }

    FVector<ProcessedPrimitive> processed(primitiveRefs.size());
    {
      const core::CScopedTimer timer{"gltf primitives"};
#pragma warning(push)
#pragma warning(disable : 4365)
      tbb::parallel_for(
          tbb::blocked_range<size_t>(0, primitiveRefs.size()),
          [&](const tbb::blocked_range<size_t>& range)
          {
            for (size_t idx = range.begin(); idx != range.end(); ++idx)
            {
              const auto& ref = primitiveRefs[idx];
              auto& result    = processed[idx];
              result.mesh =
                  processPrimitive(asset, asset.meshes[ref.meshIdx].primitives[ref.primitiveIdx], static_cast<int32>(ref.meshIdx), result.stats);
            }
          });
#pragma warning(pop)
    }

    for (size_t idx = 0; idx < processed.size(); ++idx)
    {
      auto& mesh        = processed[idx].mesh;
      const auto& stats = processed[idx].stats;

      if (stats.invalid)
      {
        ++invalidPrimitiveCount;
        continue;
      }
      if (mesh.vertices.empty() || mesh.indices.empty())
        continue;
      if (stats.tangentSpaceFailed)
        ++failedTangentSpaceCount;

      generatedNormalCount += stats.missingNormal ? 1 : 0;
      generatedTangentCount += stats.missingTangent && !stats.missingTexCoord0 ? 1 : 0;
      missingTexCoord1Count += stats.missingTexCoord1 ? 1 : 0;
      colorCount += stats.hasColor ? 1 : 0;
      skinningCount += stats.hasSkinning ? 1 : 0;
      morphTargetCount += stats.hasMorphTargets ? 1 : 0;

      if (stats.missingTexCoord0 && mesh.materialIdx >= 0 && static_cast<size_t>(mesh.materialIdx) < materialVariants.size())
      {
        auto& variantIndex = materialVariants[static_cast<size_t>(mesh.materialIdx)];
        if (variantIndex < 0)
        {
          auto variant = scene.materials[static_cast<size_t>(mesh.materialIdx)];
          clearTextureSlots(variant);
          variantIndex = static_cast<int32>(scene.materials.size());
          scene.materials.push_back(std::move(variant));
          ++disabledTextureCount;
        }
        mesh.materialIdx = variantIndex;
      }

      scene.meshes.push_back(std::move(mesh));
    }

    if (skippedPrimitiveCount > 0)
      logInfo("Skipped ", skippedPrimitiveCount, " non-triangle primitives");
    if (invalidPrimitiveCount > 0)
      logError("Mesh does not have vertex positions in ", invalidPrimitiveCount, " primitives");
    if (generatedNormalCount > 0)
      logInfo("Generated normals for ", generatedNormalCount, " primitives without NORMAL");
    if (generatedTangentCount > 0)
      logInfo("Generated tangents for ", generatedTangentCount, " primitives without a usable TANGENT");
    if (failedTangentSpaceCount > 0)
      logError("Failed to generate a tangent space for ", failedTangentSpaceCount, " primitives");
    if (missingTexCoord1Count > 0)
      logInfo("TEXCOORD_1 missing in ", missingTexCoord1Count, " primitives");
    if (colorCount > 0)
      logWarning("COLOR_0 vertex colors ignored in ", colorCount, " primitives");
    if (skinningCount > 0)
      logWarning("Skinning (JOINTS_0/WEIGHTS_0) ignored in ", skinningCount, " primitives");
    if (morphTargetCount > 0)
      logWarning("Morph targets ignored in ", morphTargetCount, " primitives");
    if (disabledTextureCount > 0)
      logInfo("Disabled textures for ", disabledTextureCount, " materials used by primitives without TEXCOORD_0");

    processNodes(asset, scene);
    filterNodesToScene(asset, scene, sceneRootNodes(asset));

    processCameras(asset, scene);
    processLights(asset, scene);

    scene.valid = true;
    return scene;
  }

  std::filesystem::path resolveGltfPath(FStringView name)
  {
    const auto meshFolder = core::getDirectoryWithExecutable() / "Resources" / "Scenes" / name;
    if (!core::folderExists(meshFolder))
    {
      logError("Mesh folder not found: ", meshFolder.string());
      return {};
    }

    std::filesystem::path preferredGlb;
    std::filesystem::path preferredGltf;
    std::filesystem::path fallbackGlb;
    std::filesystem::path fallbackGltf;
    for (const auto& entry : std::filesystem::directory_iterator(meshFolder))
    {
      std::error_code entryError;
      if (!entry.is_regular_file(entryError))
        continue;
      const auto ext = entry.path().extension().string();
      const bool isPreferred = entry.path().stem().string() == std::string{name};
      if (ext == ".glb")
      {
        if (isPreferred)
          preferredGlb = entry.path();
        else if (fallbackGlb.empty())
          fallbackGlb = entry.path();
      }
      else if (ext == ".gltf")
      {
        if (isPreferred)
          preferredGltf = entry.path();
        else if (fallbackGltf.empty())
          fallbackGltf = entry.path();
      }
    }

    if (!preferredGlb.empty())
      return preferredGlb;
    if (!fallbackGlb.empty())
      return fallbackGlb;
    if (!preferredGltf.empty())
      return preferredGltf;
    if (!fallbackGltf.empty())
      return fallbackGltf;

    logError("No .gltf or .glb file found in: ", meshFolder.string());
    return {};
  }
}

core::RawSceneData asset::loadGltfScene(FStringView name)
{
  const auto path = resolveGltfPath(name);
  if (path.empty())
    return {};

  logInfo("Loading gltf from: ", path.string());

  const core::CScopedTimer loadTimer{"gltf load"};

  fastgltf::Parser parser{static_cast<fastgltf::Extensions>(~0U)};
  auto data = fastgltf::GltfDataBuffer::FromPath(path);
  if (data.error() != fastgltf::Error::None)
  {
    logError("Failed to load gltf file");
    return {};
  }

  const auto parseOptions = fastgltf::Options::LoadExternalBuffers | fastgltf::Options::DecomposeNodeMatrices |
                            fastgltf::Options::GenerateMeshIndices;

  const auto parseAsset = [&]() -> decltype(parser.loadGltf(data.get(), path.parent_path(), parseOptions))
  {
    const core::CScopedTimer parseTimer{"gltf parse"};
    return parser.loadGltf(data.get(), path.parent_path(), parseOptions);
  };

  auto asset = parseAsset();
  if (asset.error() != fastgltf::Error::None)
  {
    logError(fastgltf::getErrorMessage(asset.error()));
    return {};
  }

  const core::CScopedTimer processTimer{"gltf process"};
  return processAsset(asset.get(), path.parent_path());
}
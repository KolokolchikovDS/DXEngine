module;
#include <Shared/SharedRenderTypes.h>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <string_view>
#include <system_error>

#pragma warning(push, 0)
#include <oneapi/tbb/blocked_range.h>
#include <oneapi/tbb/parallel_for.h>
#pragma warning(pop)

module Engine.Runtime.Assets.SceneManager;

import Engine.Runtime.Assets.Cache;
import Engine.Runtime.Assets.MeshletBuilder;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.FileSystem;
import Engine.Foundation.Hash;
import Engine.Foundation.Logger;
import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.StringUtils;

namespace
{
  using asset::CBinaryWriter;
  using asset::EAssetKind;
  using asset::ESectionId;
  using asset::SCacheFileEntry;
  using asset::SCacheMeta;
  using asset::SCacheSourceFile;
  using asset::SPreparedMaterial;
  using asset::SPreparedScene;
  using asset::STextureBlobHeader;

  // Раскладка типов, которые уходят в контейнер побайтово. Она часть формата: смена любого размера -
  // это новая версия c_cacheFormatVersion, а не «поправим молча».
  static_assert(sizeof(VertexPosition) == 8);
  static_assert(sizeof(VertexAttribute) == 20);
  static_assert(sizeof(Meshlet) == 16);
  static_assert(sizeof(MeshletBounds) == 48);
  static_assert(sizeof(MeshLod) == 16);
  static_assert(sizeof(Vec2) == 8);
  static_assert(sizeof(Vec3) == 12);
  static_assert(sizeof(Vec4) == 16);
  static_assert(sizeof(Matrix) == 64);

  // Порядок секций фиксирован: writer объявляет его при открытии, reader обязан объявить тот же.
  const core::FVector<ESectionId> c_sceneSections{
      ESectionId::Meta,
      ESectionId::Sources,
      ESectionId::SceneGraph,
      ESectionId::Materials,
      ESectionId::Geometry,
      ESectionId::Textures};

  double elapsedMsSince(const std::chrono::steady_clock::time_point& start)
  {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
  }

  // ================ Запись секций ================

  void writeMeta(CBinaryWriter& writer, FStringView name, const SPreparedScene& prepared)
  {
    // Время кухни отдельно не хранится: его несёт mtime самого контейнера, поэтому контейнер остаётся
    // байт-в-байт воспроизводимым.
    SCacheMeta meta{};
    meta.meshletCount   = prepared.meshletCount;
    meta.textureCount   = prepared.textures.size();
    meta.textureBytes   = prepared.textureDecodeBytes;
    meta.meshCount      = prepared.geometries.size();
    meta.materialCount  = prepared.materials.size();

    writer.writePod(meta);
    writer.writeString(name);
    // Дайджест кухонных настроек: по нему видно, чем контейнер приготовлен, без сверки с бинарником.
    writer.writeString(asset::cookSettingsDigest());
  }

  void writeSources(CBinaryWriter& writer, const core::FVector<SCacheSourceFile>& sources)
  {
    writer.writePod(static_cast<uint32>(sources.size()));
    for (const auto& source : sources)
    {
      SCacheFileEntry entry{};
      entry.bytes       = source.bytes;
      entry.fingerprint = source.fingerprint;
      entry.pathBytes   = static_cast<uint32>(source.path.size());
      entry.reserved    = 0;

      writer.writePod(entry);
      writer.writeRaw(source.path.data(), source.path.size());
    }
  }

  void writeSceneGraph(CBinaryWriter& writer, const SPreparedScene& prepared)
  {
    const auto& raw = prepared.raw;

    writer.writePod(static_cast<uint32>(raw.nodes.size()));
    for (const auto& node : raw.nodes)
    {
      writer.writeString(node.debugName);
      writer.writePod(node.localTransform);
      writer.writePod(node.parentIndex);
      writer.writePod(node.meshIndex);
      writer.writePod(node.cameraIndex);
      writer.writePod(node.lightIndex);
    }

    writer.writePod(static_cast<uint32>(raw.cameras.size()));
    for (const auto& camera : raw.cameras)
    {
      writer.writeString(camera.debugName);
      writer.writePod(camera.nodeIndex);
      writer.writePod(camera.yfov);
      writer.writePod(camera.aspect);
      writer.writePod(camera.znear);
      writer.writePod(camera.zfar);
      writer.writePod(static_cast<uint8>(camera.isPerspective ? 1 : 0));
    }

    writer.writePod(static_cast<uint32>(raw.lights.size()));
    for (const auto& light : raw.lights)
    {
      writer.writeString(light.debugName);
      writer.writePod(light.nodeIndex);
      writer.writePod(static_cast<uint8>(light.type));
      writer.writePod(light.color);
      writer.writePod(light.intensity);
      writer.writePod(light.range);
      writer.writePod(light.innerConeAngle);
      writer.writePod(light.outerConeAngle);
    }

    writer.writeVector(prepared.meshIndexPerPart);
    writer.writeVector(prepared.facingSumPerPart);
  }

  // TextureSlot заканчивается bool, поэтому в структуре есть паддинг: побайтовая запись положила бы в
  // контейнер неинициализированные байты и убила бы детерминизм кухни, так что поля пишутся явно.
  void writeTextureSlot(CBinaryWriter& writer, const core::TextureSlot& slot)
  {
    writer.writePod(slot.imageIndex);
    writer.writePod(slot.uvChannel);
    writer.writePod(slot.samplerIndex);
    writer.writePod(slot.uvOffset);
    writer.writePod(slot.uvScale);
    writer.writePod(slot.uvRotation);
    writer.writePod(static_cast<uint8>(slot.hasTransform ? 1 : 0));
  }

  void writeMaterials(CBinaryWriter& writer, const SPreparedScene& prepared)
  {
    // Поля RawMaterialData перечислены явно и в том же порядке на чтении: смена структуры обязана
    // сопровождаться подъёмом c_cacheFormatVersion, иначе старый контейнер будет отвергнут по версии.
    const auto writeSlot = [&writer](const core::TextureSlot& slot) { writeTextureSlot(writer, slot); };

    writer.writePod(static_cast<uint32>(prepared.materials.size()));
    for (const auto& material : prepared.materials)
    {
      const auto& raw = material.raw;

      writeSlot(raw.baseColor);
      writeSlot(raw.metallicRoughness);
      writeSlot(raw.normal);
      writeSlot(raw.occlusion);
      writeSlot(raw.emissive);
      writeSlot(raw.specular);
      writeSlot(raw.specularColor);
      writeSlot(raw.transmission);
      writeSlot(raw.thickness);
      writeSlot(raw.clearcoat);
      writeSlot(raw.clearcoatRoughness);
      writeSlot(raw.clearcoatNormal);
      writeSlot(raw.sheenColor);
      writeSlot(raw.sheenRoughness);
      writeSlot(raw.anisotropy);

      writer.writePod(raw.baseColorFactor);
      writer.writePod(raw.metallicFactor);
      writer.writePod(raw.roughnessFactor);
      writer.writePod(raw.emissiveFactor);
      writer.writePod(static_cast<uint8>(raw.alphaMode));
      writer.writePod(raw.alphaCutoff);
      writer.writePod(static_cast<uint8>(raw.hasSpecGloss ? 1 : 0));
      writer.writePod(static_cast<uint8>(raw.doubleSided ? 1 : 0));
      writer.writePod(static_cast<uint8>(raw.unlit ? 1 : 0));
      writer.writePod(raw.normalScale);
      writer.writePod(raw.occlusionStrength);
      writer.writePod(raw.emissiveStrength);
      writer.writePod(raw.specularFactor);
      writer.writePod(raw.specularColorFactor);
      writer.writePod(raw.ior);
      writer.writePod(raw.transmissionFactor);
      writer.writePod(raw.thicknessFactor);
      writer.writePod(raw.attenuationColor);
      writer.writePod(raw.attenuationDistance);
      writer.writePod(raw.clearcoatFactor);
      writer.writePod(raw.clearcoatRoughnessFactor);
      writer.writePod(raw.clearcoatNormalScale);
      writer.writePod(raw.sheenColorFactor);
      writer.writePod(raw.sheenRoughnessFactor);
      writer.writePod(raw.anisotropyStrength);
      writer.writePod(raw.anisotropyRotation);
      writer.writeString(raw.debugName);

      writer.writeRaw(material.textureKeys, sizeof(material.textureKeys));
      writer.writePod(material.samplerFlags);
      writer.writePod(material.key);
    }
  }

  void writeGeometry(CBinaryWriter& writer, const SPreparedScene& prepared)
  {
    writer.writePod(static_cast<uint32>(prepared.geometries.size()));
    for (const auto& geometry : prepared.geometries)
    {
      writer.writeVector(geometry.vertexPos);
      writer.writeVector(geometry.vertexAttrs);
      writer.writeVector(geometry.meshlets);
      writer.writeVector(geometry.meshletBounds);
      writer.writeVector(geometry.meshletTriangleIndices);
      writer.writeVector(geometry.lods);
      writer.writePod(geometry.meshBounds);
      writer.writePod(geometry.materialIdx);
      writer.writePod(geometry.shadowLodIndex);
    }
  }

  // Блобы текстур пишутся до контейнера: существование контейнера означает, что весь его набор
  // текстур на диске уже есть. Уже декодированная ранее текстура переиспользуется как есть - это
  // кросс-сценная дедупликация на уровне кухни.
  bool writeTextureBlobs(
      FStringView name,
      const SPreparedScene& prepared,
      core::FVector<STextureBlobHeader>& entries,
      asset::SCacheCookStats& stats)
  {
    entries.resize(prepared.textures.size());
    for (size_t idx = 0; idx < prepared.textures.size(); ++idx)
    {
      const auto& texture = prepared.textures[idx];
      const auto& decoded = texture.decoded;
      auto& entry         = entries[idx];

      if (!decoded.valid || decoded.pixels.empty())
        continue;

      const auto blobPath = asset::textureBlobPath(texture.key);

      STextureBlobHeader existing{};
      const bool reusable = asset::probeTextureBlob(blobPath, texture.key, existing) &&
                            existing.dxgiFormat == decoded.dxgiFormat && existing.width == decoded.width &&
                            existing.height == decoded.height && existing.mipLevels == decoded.mipLevels &&
                            existing.payloadBytes == decoded.pixels.size();
      if (reusable)
      {
        entry = existing;
        ++stats.texturesReused;
        continue;
      }

      const auto start = std::chrono::steady_clock::now();
      FString reason;
      if (!asset::writeTextureBlob(blobPath, texture.key, decoded, entry, reason))
      {
        logWarning("[COOK] ", name, ": ", reason);
        return false;
      }

      stats.textureMs += elapsedMsSince(start);
      stats.texturesBytes += decoded.pixels.size();
      ++stats.texturesWritten;
    }

    return true;
  }
}

std::filesystem::path asset::sourceAssetFolder(FStringView name)
{
  return core::getDirectoryWithExecutable() / "Resources" / "Scenes" / name;
}

bool asset::cookPreparedScene(FStringView name, EAssetKind kind, const SPreparedScene& prepared, SCacheCookStats& stats)
{
  const auto start = std::chrono::steady_clock::now();

  const auto sources = collectSourceFiles(sourceAssetFolder(name));
  if (sources.empty())
  {
    logWarning("[COOK] ", name, ": the scene folder has no readable files, nothing to cook");
    return false;
  }

  core::FVector<STextureBlobHeader> textureEntries;
  if (!writeTextureBlobs(name, prepared, textureEntries, stats))
    return false;

  const auto path = containerPath(kind, name);

  CBinaryWriter writer;
  if (!writer.open(path, kind, c_sceneSections))
    return false;

  writer.beginSection(ESectionId::Meta);
  writeMeta(writer, name, prepared);
  writer.endSection();

  writer.beginSection(ESectionId::Sources);
  writeSources(writer, sources);
  writer.endSection();

  writer.beginSection(ESectionId::SceneGraph);
  writeSceneGraph(writer, prepared);
  writer.endSection();

  writer.beginSection(ESectionId::Materials);
  writeMaterials(writer, prepared);
  writer.endSection();

  writer.beginSection(ESectionId::Geometry);
  writeGeometry(writer, prepared);
  writer.endSection();

  writer.beginSection(ESectionId::Textures);
  writer.writeVector(textureEntries);
  writer.endSection();

  if (!writer.finish(cookFingerprint()))
    return false;

  std::error_code sizeError;
  stats.containerBytes = std::filesystem::file_size(path, sizeError);
  stats.containerMs    = elapsedMsSince(start) - stats.textureMs;

  logInfo(
      "[COOK] ",
      name,
      ": container ",
      formatBytes(stats.containerBytes),
      " (",
      prepared.meshletCount,
      " meshlets, ",
      prepared.geometries.size(),
      " meshes, ",
      prepared.materials.size(),
      " materials) + ",
      stats.texturesWritten,
      " new textures (",
      formatBytes(stats.texturesBytes),
      ", ",
      stats.texturesReused,
      " reused) in ",
      elapsedMsSince(start),
      " ms");

  return true;
}

// ================ Чтение секций ================

namespace
{
  bool failFromReader(const asset::CBinaryReader& reader, FString& reason)
  {
    reason = reader.failReason().empty() ? FString{"container is damaged"} : reader.failReason();
    return false;
  }

  bool readMeta(asset::CBinaryReader& reader, SCacheMeta& meta, FStringView expectedName, FString& reason)
  {
    if (!reader.beginSection(ESectionId::Meta))
      return failFromReader(reader, reason);

    FString assetName;
    FString digest;
    const bool ok = reader.readPod(meta) && reader.readString(assetName) && reader.readString(digest) && reader.endSection();
    if (!ok)
      return failFromReader(reader, reason);

    const std::string_view stored{assetName.data(), assetName.size()};
    if (stored != std::string_view{expectedName.data(), expectedName.size()})
    {
      reason = utils::formatToFstring("container holds {} instead of {}", stored, expectedName);
      return false;
    }
    return true;
  }

  bool readSources(asset::CBinaryReader& reader, core::FVector<SCacheSourceFile>& sources, FString& reason)
  {
    if (!reader.beginSection(ESectionId::Sources))
      return failFromReader(reader, reason);

    uint32 sourceCount = 0;
    if (!reader.readPod(sourceCount))
      return failFromReader(reader, reason);

    sources.resize(sourceCount);
    for (auto& source : sources)
    {
      SCacheFileEntry entry{};
      if (!reader.readPod(entry))
        return failFromReader(reader, reason);

      source.path.resize(entry.pathBytes);
      if (entry.pathBytes != 0 && !reader.readRaw(source.path.data(), entry.pathBytes))
        return failFromReader(reader, reason);

      source.bytes       = entry.bytes;
      source.fingerprint = entry.fingerprint;
    }

    if (!reader.endSection())
      return failFromReader(reader, reason);
    return true;
  }

  bool readSceneGraph(asset::CBinaryReader& reader, SPreparedScene& scene, FString& reason)
  {
    if (!reader.beginSection(ESectionId::SceneGraph))
      return failFromReader(reader, reason);

    uint32 nodeCount = 0;
    if (!reader.readPod(nodeCount))
      return failFromReader(reader, reason);

    scene.raw.nodes.resize(nodeCount);
    for (auto& node : scene.raw.nodes)
    {
      const bool ok = reader.readString(node.debugName) && reader.readPod(node.localTransform) && reader.readPod(node.parentIndex) &&
                      reader.readPod(node.meshIndex) && reader.readPod(node.cameraIndex) && reader.readPod(node.lightIndex);
      if (!ok)
        return failFromReader(reader, reason);
    }

    uint32 cameraCount = 0;
    if (!reader.readPod(cameraCount))
      return failFromReader(reader, reason);

    scene.raw.cameras.resize(cameraCount);
    for (auto& camera : scene.raw.cameras)
    {
      uint8 isPerspective = 1;
      const bool ok = reader.readString(camera.debugName) && reader.readPod(camera.nodeIndex) && reader.readPod(camera.yfov) &&
                      reader.readPod(camera.aspect) && reader.readPod(camera.znear) && reader.readPod(camera.zfar) && reader.readPod(isPerspective);
      if (!ok)
        return failFromReader(reader, reason);
      camera.isPerspective = isPerspective != 0;
    }

    uint32 lightCount = 0;
    if (!reader.readPod(lightCount))
      return failFromReader(reader, reason);

    scene.raw.lights.resize(lightCount);
    for (auto& light : scene.raw.lights)
    {
      uint8 type = 0;
      const bool ok = reader.readString(light.debugName) && reader.readPod(light.nodeIndex) && reader.readPod(type) &&
                      reader.readPod(light.color) && reader.readPod(light.intensity) && reader.readPod(light.range) &&
                      reader.readPod(light.innerConeAngle) && reader.readPod(light.outerConeAngle);
      if (!ok)
        return failFromReader(reader, reason);
      light.type = static_cast<core::ELightType>(type);
    }

    if (!reader.readVector(scene.meshIndexPerPart) || !reader.readVector(scene.facingSumPerPart))
      return failFromReader(reader, reason);
    if (!reader.endSection())
      return failFromReader(reader, reason);
    return true;
  }

  // Зеркало writeTextureSlot: паддинг TextureSlot в контейнер не попадает.
  bool readTextureSlot(asset::CBinaryReader& reader, core::TextureSlot& slot)
  {
    uint8 hasTransform = 0;
    const bool ok = reader.readPod(slot.imageIndex) && reader.readPod(slot.uvChannel) && reader.readPod(slot.samplerIndex) &&
                    reader.readPod(slot.uvOffset) && reader.readPod(slot.uvScale) && reader.readPod(slot.uvRotation) &&
                    reader.readPod(hasTransform);
    slot.hasTransform = hasTransform != 0;
    return ok;
  }

  bool readMaterials(asset::CBinaryReader& reader, SPreparedScene& scene, FString& reason)
  {
    if (!reader.beginSection(ESectionId::Materials))
      return failFromReader(reader, reason);

    uint32 materialCount = 0;
    if (!reader.readPod(materialCount))
      return failFromReader(reader, reason);

    scene.materials.resize(materialCount);
    scene.raw.materials.reserve(materialCount);

    for (auto& material : scene.materials)
    {
      auto& raw = material.raw;

      const bool slotsRead = readTextureSlot(reader, raw.baseColor) && readTextureSlot(reader, raw.metallicRoughness) &&
                             readTextureSlot(reader, raw.normal) && readTextureSlot(reader, raw.occlusion) &&
                             readTextureSlot(reader, raw.emissive) && readTextureSlot(reader, raw.specular) &&
                             readTextureSlot(reader, raw.specularColor) && readTextureSlot(reader, raw.transmission) &&
                             readTextureSlot(reader, raw.thickness) && readTextureSlot(reader, raw.clearcoat) &&
                             readTextureSlot(reader, raw.clearcoatRoughness) && readTextureSlot(reader, raw.clearcoatNormal) &&
                             readTextureSlot(reader, raw.sheenColor) && readTextureSlot(reader, raw.sheenRoughness) &&
                             readTextureSlot(reader, raw.anisotropy);
      if (!slotsRead)
        return failFromReader(reader, reason);

      uint8 alphaMode   = 0;
      uint8 hasSpecGloss = 0;
      uint8 doubleSided = 0;
      uint8 unlit       = 0;

      bool ok = reader.readPod(raw.baseColorFactor) && reader.readPod(raw.metallicFactor) && reader.readPod(raw.roughnessFactor) &&
                reader.readPod(raw.emissiveFactor) && reader.readPod(alphaMode) && reader.readPod(raw.alphaCutoff) &&
                reader.readPod(hasSpecGloss) && reader.readPod(doubleSided) && reader.readPod(unlit) &&
                reader.readPod(raw.normalScale) && reader.readPod(raw.occlusionStrength) && reader.readPod(raw.emissiveStrength) &&
                reader.readPod(raw.specularFactor) && reader.readPod(raw.specularColorFactor) && reader.readPod(raw.ior) &&
                reader.readPod(raw.transmissionFactor) && reader.readPod(raw.thicknessFactor) && reader.readPod(raw.attenuationColor) &&
                reader.readPod(raw.attenuationDistance) && reader.readPod(raw.clearcoatFactor) &&
                reader.readPod(raw.clearcoatRoughnessFactor) && reader.readPod(raw.clearcoatNormalScale) &&
                reader.readPod(raw.sheenColorFactor) && reader.readPod(raw.sheenRoughnessFactor) &&
                reader.readPod(raw.anisotropyStrength) && reader.readPod(raw.anisotropyRotation) && reader.readString(raw.debugName);
      if (!ok)
        return failFromReader(reader, reason);

      raw.alphaMode   = static_cast<core::EAlphaMode>(alphaMode);
      raw.hasSpecGloss = hasSpecGloss != 0;
      raw.doubleSided = doubleSided != 0;
      raw.unlit       = unlit != 0;

      ok = reader.readRaw(material.textureKeys, sizeof(material.textureKeys)) && reader.readPod(material.samplerFlags) &&
           reader.readPod(material.key);
      if (!ok)
        return failFromReader(reader, reason);

      // Узлы и материалы нужны сборке сцены: обход дерева идёт по raw.nodes, а меш-диапазоны - по
      // meshIndexPerPart, поэтому сырая геометрия тут не требуется.
      scene.raw.materials.push_back(raw);
    }

    if (!reader.endSection())
      return failFromReader(reader, reason);
    return true;
  }

  bool readGeometry(asset::CBinaryReader& reader, SPreparedScene& scene, asset::SCacheReadStats& stats, FString& reason)
  {
    if (!reader.beginSection(ESectionId::Geometry))
      return failFromReader(reader, reason);

    uint32 partCount = 0;
    if (!reader.readPod(partCount))
      return failFromReader(reader, reason);

    scene.geometries.resize(partCount);
    for (auto& geometry : scene.geometries)
    {
      const bool ok = reader.readVector(geometry.vertexPos) && reader.readVector(geometry.vertexAttrs) &&
                      reader.readVector(geometry.meshlets) && reader.readVector(geometry.meshletBounds) &&
                      reader.readVector(geometry.meshletTriangleIndices) && reader.readVector(geometry.lods) &&
                      reader.readPod(geometry.meshBounds) && reader.readPod(geometry.materialIdx) && reader.readPod(geometry.shadowLodIndex);
      if (!ok)
        return failFromReader(reader, reason);

      scene.meshletCount += geometry.meshlets.size();
    }

    if (!reader.endSection())
      return failFromReader(reader, reason);

    // Ray tracing geometry is not stored: it is a pure function of the meshlet arrays and cheaper to
    // rebuild across the pool than to read a few hundred megabytes from disk.
    const auto start = std::chrono::steady_clock::now();
#pragma warning(push)
#pragma warning(disable : 4365)
    tbb::parallel_for(
        tbb::blocked_range<size_t>(0, scene.geometries.size()),
        [&](const tbb::blocked_range<size_t>& range)
        {
          for (size_t idx = range.begin(); idx != range.end(); ++idx)
            asset::buildRayTracingGeometry(scene.geometries[idx]);
        });
#pragma warning(pop)
    stats.rtGeometryMs = elapsedMsSince(start);

    return true;
  }

  bool readTextures(asset::CBinaryReader& reader, SPreparedScene& scene, asset::SCacheReadStats& stats, FString& reason)
  {
    if (!reader.beginSection(ESectionId::Textures))
      return failFromReader(reader, reason);

    core::FVector<STextureBlobHeader> entries;
    const bool tableRead = reader.readVector(entries) && reader.endSection();
    if (!tableRead)
      return failFromReader(reader, reason);

    const auto start = std::chrono::steady_clock::now();
    scene.textures.resize(entries.size());
    core::FVector<FString> failures(entries.size());
    std::atomic<bool> failed{false};

#pragma warning(push)
#pragma warning(disable : 4365)
    tbb::parallel_for(
        tbb::blocked_range<size_t>(0, entries.size()),
        [&](const tbb::blocked_range<size_t>& range)
        {
          for (size_t idx = range.begin(); idx != range.end(); ++idx)
          {
            const auto& entry = entries[idx];
            auto& texture     = scene.textures[idx];
            texture.key       = entry.key;

            FString blobReason;
            if (!asset::readTextureBlob(asset::textureBlobPath(entry.key), entry.key, texture.decoded, blobReason))
            {
              failures[idx] = std::move(blobReason);
              failed.store(true);
              continue;
            }

            const bool matches = texture.decoded.dxgiFormat == entry.dxgiFormat && texture.decoded.width == entry.width &&
                                 texture.decoded.height == entry.height && texture.decoded.mipLevels == entry.mipLevels &&
                                 texture.decoded.pixels.size() == entry.payloadBytes;
            if (!matches)
            {
              failures[idx] = FString{"texture blob does not match the container table"};
              failed.store(true);
            }
          }
        });
#pragma warning(pop)

    stats.textureMs += elapsedMsSince(start);

    if (failed.load())
    {
      for (auto& failure : failures)
      {
        if (!failure.empty())
        {
          reason = std::move(failure);
          return false;
        }
      }
      reason = FString{"texture blobs are inconsistent"};
      return false;
    }

    for (const auto& texture : scene.textures)
    {
      if (!texture.decoded.valid)
        continue;
      ++scene.textureDecodeCount;
      scene.textureDecodeBytes += texture.decoded.pixels.size();
      stats.texturesBytes += texture.decoded.pixels.size();
    }

    return true;
  }
}

bool asset::readCachedScene(
    FStringView name,
    bool meshOnly,
    SPreparedScene& prepared,
    SCacheReadStats& stats,
    FString& missReason)
{
  const auto kind        = meshOnly ? EAssetKind::Mesh : EAssetKind::Scene;
  const auto path        = containerPath(kind, name);
  const auto fingerprint = cookFingerprint();

  CBinaryReader reader;
  if (!reader.open(path, kind))
  {
    missReason = reader.failReason();
    return false;
  }
  if (reader.header().cookFingerprint != fingerprint)
  {
    missReason = utils::formatToFstring(
        "cooked by a different pipeline ({:#x} instead of {:#x})", reader.header().cookFingerprint, fingerprint);
    return false;
  }

  std::error_code sizeError;
  stats.containerBytes = std::filesystem::file_size(path, sizeError);

  const auto start = std::chrono::steady_clock::now();
  SPreparedScene loaded;

  SCacheMeta meta{};
  const bool metaRead = readMeta(reader, meta, name, missReason);
  if (!metaRead)
    return false;

  core::FVector<SCacheSourceFile> sources;
  if (!readSources(reader, sources, missReason))
    return false;

  if (compareSourceFiles(sourceAssetFolder(name), sources, missReason) == ESourceState::Mismatch)
    return false;

  if (!readSceneGraph(reader, loaded, missReason) || !readMaterials(reader, loaded, missReason) ||
      !readGeometry(reader, loaded, stats, missReason) || !readTextures(reader, loaded, stats, missReason))
    return false;

  stats.containerMs = elapsedMsSince(start) - stats.textureMs;
  loaded.textureDecodeMs = stats.textureMs;
  loaded.fromCache        = true;
  loaded.raw.valid        = true;

  buildLightFixtures(loaded);

  prepared = std::move(loaded);
  return true;
}

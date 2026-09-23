module;
#include <Shared/SharedRenderTypes.h>

#include <chrono>
#include <filesystem>
#include <system_error>

module Engine.Runtime.Assets.SceneManager;

import Engine.Runtime.Assets.Cache;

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

  uint64 currentUnixMs()
  {
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    return static_cast<uint64>(std::chrono::duration_cast<std::chrono::milliseconds>(now).count());
  }

  // ================ Запись секций ================

  void writeMeta(CBinaryWriter& writer, FStringView name, const SPreparedScene& prepared)
  {
    SCacheMeta meta{};
    meta.builtUnixMs    = currentUnixMs();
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
      entry.mtime       = source.mtime;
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

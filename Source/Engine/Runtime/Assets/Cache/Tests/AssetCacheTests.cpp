#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include <oneapi/tbb/scalable_allocator.h>

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Hash;
import Engine.Foundation.RenderTypes;
import Engine.Runtime.Assets.Cache;

namespace
{
  struct SFixturePod
  {
    uint32 id{0};
    float weight{0.0f};
    uint64 fill{0};
  };
  static_assert(std::is_trivially_copyable_v<SFixturePod>);

  std::filesystem::path freshFolder(std::string_view name)
  {
    const auto folder = std::filesystem::temp_directory_path() / "dxengine_asset_cache_tests" / std::string{name};
    std::error_code error;
    std::filesystem::remove_all(folder, error);
    std::filesystem::create_directories(folder);
    return folder;
  }

  void writeBytes(const std::filesystem::path& path, size_t count, std::byte value)
  {
    std::error_code directoryError;
    std::filesystem::create_directories(path.parent_path(), directoryError);

    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    std::vector<char> buffer(count, std::to_integer<char>(value));
    if (count > 0)
      file.write(buffer.data(), static_cast<std::streamsize>(buffer.size()));
  }

  std::vector<std::byte> readBytes(const std::filesystem::path& path)
  {
    std::ifstream file(path, std::ios::binary);
    file.seekg(0, std::ios::end);
    const auto size = static_cast<size_t>(file.tellg());
    file.seekg(0, std::ios::beg);

    std::vector<std::byte> bytes(size);
    if (size > 0)
      file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(size));
    return bytes;
  }

  void patchByte(const std::filesystem::path& path, uint64 offset, uint8 value)
  {
    std::fstream file(path, std::ios::binary | std::ios::in | std::ios::out);
    ASSERT_TRUE(file.is_open());
    file.seekp(static_cast<std::streamoff>(offset));
    file.write(reinterpret_cast<const char*>(&value), 1);
    ASSERT_TRUE(file.good());
  }

  void writeTestContainer(const std::filesystem::path& path, uint64 fingerprint = 0xabcull)
  {
    const FVector<uint32> ids{1, 2, 3, 4};

    asset::CBinaryWriter writer;
    ASSERT_TRUE(writer.open(path, asset::EAssetKind::Scene, {asset::ESectionId::Meta, asset::ESectionId::Geometry}));
    ASSERT_TRUE(writer.beginSection(asset::ESectionId::Meta));
    writer.writeString("bistro");
    writer.writePod(static_cast<uint64>(7));
    ASSERT_TRUE(writer.endSection());
    ASSERT_TRUE(writer.beginSection(asset::ESectionId::Geometry));
    writer.writeVector(ids);
    ASSERT_TRUE(writer.endSection());
    ASSERT_TRUE(writer.finish(fingerprint));
  }

  std::string toStdString(const FString& text)
  {
    return std::string{text.data(), text.size()};
  }
}

TEST(CacheContainer, RoundTripsSectionsAndPayloads)
{
  const auto folder = freshFolder("container_roundtrip");
  const auto path   = folder / "asset.dxscene";

  const FVector<SFixturePod> pods{{1, 0.5f, 7}, {2, 1.5f, 9}};
  const FVector<std::byte> payload{std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}};
  const FString text = "bistro/материал";

  asset::CBinaryWriter writer;
  ASSERT_TRUE(writer.open(path, asset::EAssetKind::Scene, {asset::ESectionId::Meta, asset::ESectionId::Geometry}));
  ASSERT_TRUE(writer.beginSection(asset::ESectionId::Meta));
  writer.writeVector(pods);
  writer.writeString(text);
  ASSERT_TRUE(writer.endSection());
  ASSERT_TRUE(writer.beginSection(asset::ESectionId::Geometry));
  writer.writeRaw(payload.data(), payload.size());
  ASSERT_TRUE(writer.endSection());
  ASSERT_TRUE(writer.finish(0x1234ull));

  asset::CBinaryReader reader;
  ASSERT_TRUE(reader.open(path, asset::EAssetKind::Scene));
  EXPECT_EQ(reader.header().cookFingerprint, 0x1234ull);
  EXPECT_EQ(reader.header().kind, static_cast<uint32>(asset::EAssetKind::Scene));
  EXPECT_TRUE(reader.hasSection(asset::ESectionId::Meta));
  EXPECT_TRUE(reader.hasSection(asset::ESectionId::Geometry));

  ASSERT_TRUE(reader.beginSection(asset::ESectionId::Meta));
  FVector<SFixturePod> readPods;
  ASSERT_TRUE(reader.readVector(readPods));
  ASSERT_EQ(readPods.size(), pods.size());
  EXPECT_EQ(readPods[0].id, pods[0].id);
  EXPECT_FLOAT_EQ(readPods[0].weight, pods[0].weight);
  EXPECT_EQ(readPods[0].fill, pods[0].fill);
  EXPECT_EQ(readPods[1].id, pods[1].id);
  FString readText;
  ASSERT_TRUE(reader.readString(readText));
  EXPECT_EQ(toStdString(readText), toStdString(text));
  ASSERT_TRUE(reader.endSection());

  ASSERT_TRUE(reader.beginSection(asset::ESectionId::Geometry));
  std::vector<std::byte> readPayload(payload.size());
  ASSERT_TRUE(reader.readRaw(readPayload.data(), readPayload.size()));
  EXPECT_EQ(readPayload, std::vector<std::byte>(payload.begin(), payload.end()));
  ASSERT_TRUE(reader.endSection());
  EXPECT_TRUE(reader.valid());
}

TEST(CacheContainer, IsByteIdenticalForTheSameContent)
{
  const auto folder = freshFolder("container_determinism");
  writeTestContainer(folder / "first.dxscene");
  writeTestContainer(folder / "second.dxscene");

  EXPECT_EQ(readBytes(folder / "first.dxscene"), readBytes(folder / "second.dxscene"));
}

TEST(CacheContainer, RejectsMissingDamagedAndTruncatedFiles)
{
  const auto folder = freshFolder("container_reject");
  const auto path   = folder / "asset.dxscene";

  asset::CBinaryReader reader;
  EXPECT_FALSE(reader.open(path, asset::EAssetKind::Scene));
  EXPECT_FALSE(reader.valid());

  writeTestContainer(path);
  ASSERT_TRUE(reader.open(path, asset::EAssetKind::Scene));
  EXPECT_FALSE(reader.hasSection(asset::ESectionId::Textures));

  // Другой вид ассета не читается этим контейнером.
  EXPECT_FALSE(reader.open(path, asset::EAssetKind::Mesh));
  EXPECT_FALSE(reader.valid());
  EXPECT_FALSE(reader.failReason().empty());

  // Магия.
  auto damaged = folder / "magic.dxscene";
  std::filesystem::copy_file(path, damaged);
  patchByte(damaged, 0, 0x7f);
  EXPECT_FALSE(reader.open(damaged, asset::EAssetKind::Scene));

  // Версия формата.
  damaged = folder / "version.dxscene";
  std::filesystem::copy_file(path, damaged);
  patchByte(damaged, 16, 0x99);
  EXPECT_FALSE(reader.open(damaged, asset::EAssetKind::Scene));

  // Обрезанный файл.
  damaged = folder / "truncated.dxscene";
  std::filesystem::copy_file(path, damaged);
  std::filesystem::resize_file(damaged, 16);
  EXPECT_FALSE(reader.open(damaged, asset::EAssetKind::Scene));

  // Порча внутри payload'а: секция читается, но не сходится checksum.
  damaged = folder / "payload.dxscene";
  std::filesystem::copy_file(path, damaged);
  const auto size = std::filesystem::file_size(damaged);
  patchByte(damaged, size - 1, 0x55);
  ASSERT_TRUE(reader.open(damaged, asset::EAssetKind::Scene));
  ASSERT_TRUE(reader.beginSection(asset::ESectionId::Meta));
  FString text;
  ASSERT_TRUE(reader.readString(text));
  uint64 number = 0;
  ASSERT_TRUE(reader.readPod(number));
  ASSERT_TRUE(reader.endSection());
  ASSERT_TRUE(reader.beginSection(asset::ESectionId::Geometry));
  FVector<uint32> ids;
  ASSERT_TRUE(reader.readVector(ids));
  EXPECT_FALSE(reader.endSection());
  EXPECT_FALSE(reader.valid());
}

TEST(CacheContainer, RejectsAVectorWhoseLayoutChanged)
{
  const auto folder = freshFolder("container_stride");
  const auto path   = folder / "asset.dxscene";
  writeTestContainer(path);

  asset::CBinaryReader reader;
  ASSERT_TRUE(reader.open(path, asset::EAssetKind::Scene));
  ASSERT_TRUE(reader.beginSection(asset::ESectionId::Meta));
  FString text;
  ASSERT_TRUE(reader.readString(text));
  uint64 number = 0;
  ASSERT_TRUE(reader.readPod(number));
  ASSERT_TRUE(reader.endSection());
  ASSERT_TRUE(reader.beginSection(asset::ESectionId::Geometry));

  FVector<SFixturePod> pods;
  EXPECT_FALSE(reader.readVector(pods));
  EXPECT_FALSE(reader.valid());
  EXPECT_FALSE(reader.failReason().empty());
}

TEST(CacheSources, DetectsAddedChangedAndTouchedFiles)
{
  const auto folder = freshFolder("sources");
  const auto scene  = folder / "a.dds";
  writeBytes(scene, 9000, std::byte{0x11});
  writeBytes(folder / "sub" / "b.bin", 2000, std::byte{0x22});

  auto recorded = asset::collectSourceFiles(folder);
  ASSERT_EQ(recorded.size(), 2u);
  EXPECT_EQ(recorded[0].path, FString{"a.dds"});
  EXPECT_EQ(recorded[1].path, FString{"sub/b.bin"});

  FString reason;
  EXPECT_EQ(asset::compareSourceFiles(folder, recorded, reason), asset::ESourceState::Match);

  // Время записи изменилось, содержимое - нет: кэш остаётся валидным (mtime не проверяется вовсе).
  std::filesystem::last_write_time(scene, std::filesystem::file_time_type::clock::now() + std::chrono::hours(1));
  EXPECT_EQ(asset::compareSourceFiles(folder, recorded, reason), asset::ESourceState::Match);

  // Содержимое изменилось при том же размере.
  writeBytes(scene, 9000, std::byte{0x33});
  EXPECT_EQ(asset::compareSourceFiles(folder, recorded, reason), asset::ESourceState::Mismatch);
  EXPECT_FALSE(reason.empty());

  // Добавленный файл.
  recorded = asset::collectSourceFiles(folder);
  ASSERT_EQ(recorded.size(), 2u);
  writeBytes(folder / "c.png", 128, std::byte{0x44});
  EXPECT_EQ(asset::compareSourceFiles(folder, recorded, reason), asset::ESourceState::Mismatch);

  // Удалённый файл.
  recorded = asset::collectSourceFiles(folder);
  ASSERT_EQ(recorded.size(), 3u);
  std::filesystem::remove(folder / "c.png");
  EXPECT_EQ(asset::compareSourceFiles(folder, recorded, reason), asset::ESourceState::Mismatch);
}

TEST(CacheSources, FileFingerprintMatchesTheInMemoryOne)
{
  const auto folder = freshFolder("fingerprint");
  constexpr size_t window = core::c_fingerprintWindowBytes;

  const auto boundary = folder / "boundary.bin";
  writeBytes(boundary, window * 3, std::byte{0x5a});
  const auto windowed = folder / "windowed.bin";
  writeBytes(windowed, window * 3 + 1, std::byte{0x77});
  const auto tiny = folder / "tiny.bin";
  writeBytes(tiny, 17, std::byte{0x01});

  for (const auto& path : {tiny, boundary, windowed})
  {
    const auto bytes = readBytes(path);
    asset::SFileFingerprint fingerprint;
    ASSERT_TRUE(asset::fingerprintFile(path, fingerprint));
    EXPECT_EQ(fingerprint.bytes, bytes.size());
    EXPECT_EQ(fingerprint.fingerprint, core::contentFingerprint(bytes.data(), bytes.size()));
  }
}

TEST(CacheTextureBlob, RoundTripsPayloadAndRejectsOtherKeys)
{
  const auto folder = freshFolder("texture_blob");
  const auto path   = folder / "blob.dxtex";

  core::DecodedTextureData texture;
  texture.width      = 64;
  texture.height     = 32;
  texture.mipLevels  = 3;
  texture.dxgiFormat = 98; // BC7_UNORM
  texture.valid      = true;
  texture.debugName  = "test";
  texture.pixels.resize(4096);
  for (size_t idx = 0; idx < texture.pixels.size(); ++idx)
    texture.pixels[idx] = static_cast<std::byte>(idx % 251);

  FString reason;
  asset::STextureBlobHeader written{};
  ASSERT_TRUE(asset::writeTextureBlob(path, 0x1234ull, texture, written, reason)) << toStdString(reason);
  EXPECT_EQ(written.key, 0x1234ull);
  EXPECT_EQ(written.payloadBytes, texture.pixels.size());
  EXPECT_EQ(written.dxgiFormat, texture.dxgiFormat);

  asset::STextureBlobHeader probed{};
  ASSERT_TRUE(asset::probeTextureBlob(path, 0x1234ull, probed));
  EXPECT_EQ(probed.payloadBytes, texture.pixels.size());
  EXPECT_FALSE(asset::probeTextureBlob(path, 0x4321ull, probed));

  core::DecodedTextureData read;
  ASSERT_TRUE(asset::readTextureBlob(path, 0x1234ull, read, reason)) << toStdString(reason);
  EXPECT_TRUE(read.valid);
  EXPECT_EQ(read.width, texture.width);
  EXPECT_EQ(read.height, texture.height);
  EXPECT_EQ(read.mipLevels, texture.mipLevels);
  EXPECT_EQ(read.dxgiFormat, texture.dxgiFormat);
  EXPECT_EQ(read.pixels, texture.pixels);

  core::DecodedTextureData wrongKey;
  EXPECT_FALSE(asset::readTextureBlob(path, 0x9999ull, wrongKey, reason));
  EXPECT_FALSE(reason.empty());

  core::DecodedTextureData missing;
  EXPECT_FALSE(asset::readTextureBlob(folder / "absent.dxtex", 0x1234ull, missing, reason));
}

TEST(CachePaths, NamesTheBlobByItsKey)
{
  const auto path = asset::textureBlobPath(0xabcull);
  EXPECT_EQ(path.filename().string(), "0000000000000abc.dxtex");
  EXPECT_EQ(path.parent_path().filename().string(), "Textures");
  EXPECT_EQ(path.parent_path().parent_path().filename().string(), "v1");

  const auto container = asset::containerPath(asset::EAssetKind::Mesh, "duck");
  EXPECT_EQ(container.filename().string(), "duck.dxmesh");
  EXPECT_EQ(container.parent_path().filename().string(), "Meshes");
}

TEST(CachePrune, RemovesOnlyBlobsNoContainerReferences)
{
  const auto root = freshFolder("prune");
  std::filesystem::create_directories(root / "Scenes");
  std::filesystem::create_directories(root / "Textures");

  constexpr uint64 referencedKey = 0x1111ull;
  constexpr uint64 orphanKey     = 0x2222ull;

  // Имя блоба - шестнадцатеричный ключ: сборщик читает ключ прямо из имени файла.
  const auto blobName = [](uint64 key)
  {
    char buffer[32]{};
    std::snprintf(buffer, sizeof(buffer), "%016llx.dxtex", static_cast<unsigned long long>(key));
    return std::string{buffer};
  };

  // Контейнер со ссылкой на одну текстуру; полезной нагрузки ему для сборщика не нужно.
  {
    const FVector<asset::STextureBlobHeader> entries{{asset::c_textureBlobMagic, referencedKey, 128, 0, 1, 98, 8, 8, 1, 0}};

    asset::CBinaryWriter writer;
    ASSERT_TRUE(writer.open(root / "Scenes" / "asset.dxscene", asset::EAssetKind::Scene,
                            {asset::ESectionId::Meta, asset::ESectionId::Textures}));
    ASSERT_TRUE(writer.beginSection(asset::ESectionId::Meta));
    writer.writePod(static_cast<uint32>(0));
    ASSERT_TRUE(writer.endSection());
    ASSERT_TRUE(writer.beginSection(asset::ESectionId::Textures));
    writer.writeVector(entries);
    ASSERT_TRUE(writer.endSection());
    ASSERT_TRUE(writer.finish(0x77ull));
  }

  writeBytes(root / "Textures" / blobName(referencedKey), 128, std::byte{0x01});
  writeBytes(root / "Textures" / blobName(orphanKey), 64, std::byte{0x02});
  // Файл с неразбираемым именем сборщик не трогает никогда.
  writeBytes(root / "Textures" / "not-a-key.dxtex", 32, std::byte{0x03});

  const auto pruned = asset::pruneOrphanTextureBlobs(root);
  EXPECT_EQ(pruned.removedBlobs, 1u);
  EXPECT_EQ(pruned.keptBlobs, 2u);
  EXPECT_EQ(pruned.freedBytes, 64u);
  EXPECT_TRUE(std::filesystem::exists(root / "Textures" / blobName(referencedKey)));
  EXPECT_FALSE(std::filesystem::exists(root / "Textures" / blobName(orphanKey)));
  EXPECT_TRUE(std::filesystem::exists(root / "Textures" / "not-a-key.dxtex"));

  // Повторный прогон ничего не находит.
  const auto again = asset::pruneOrphanTextureBlobs(root);
  EXPECT_EQ(again.removedBlobs, 0u);
  EXPECT_EQ(again.keptBlobs, 2u);
}

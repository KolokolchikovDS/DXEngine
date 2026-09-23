module;
// Отпечаток кухонных единиц трансляции: генерируется сборкой (CMake/GenerateCookHash.cmake), поэтому
// правка настроек или кухонного кода меняет его без ручного подъёма версии.
#include <AssetCookHash.h>
#include <Shared/SharedRenderTypes.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <unordered_set>
#include <system_error>

module Engine.Runtime.Assets.Cache;

import Engine.Foundation.FileSystem;
import Engine.Foundation.Hash;
import Engine.Foundation.Logger;
import Engine.Foundation.StringUtils;
import Engine.Foundation.CoreTypes;

namespace
{
#ifndef ASSET_COOK_SOURCE_HASH
#define ASSET_COOK_SOURCE_HASH 0ull
#endif

  // Настройки, от которых зависит результат кухни. Значения попадают и в отпечаток (инвалидация), и в
  // читаемый дайджест внутри контейнера (диагностика «почему перекухня»). Правка любой из них меняет
  // дайджест, а вместе с ним отпечаток - отдельно «вспоминать» про версию не нужно.
#define ASSET_COOK_SETTINGS(X)                    \
  X(MESHLET_CONE_WEIGHT)                          \
  X(MESHLET_MAX_LOD_COUNT)                        \
  X(MESHLET_TARGET_MESHLETS_AT_LAST)              \
  X(MESHLET_SIMPLIFY_RATIO)                       \
  X(MESHLET_BASE_TARGET_ERROR)                    \
  X(MESHLET_ERROR_GROWTH_FACTOR)                  \
  X(MESHLET_INSUFFICIENT_REDUCTION_THRESHOLD)     \
  X(MESHLET_PERMISSIVE_ERROR_MULTIPLIER)          \
  X(MESHLET_INCREASED_ERROR_MULTIPLIER)           \
  X(MESHLET_AGGRESSIVE_ERROR_MULTIPLIER)          \
  X(MESHLET_ADAPTIVE_RATIO_MID)                   \
  X(MESHLET_ADAPTIVE_RATIO_MIN)                   \
  X(MESHLET_AGGRESSIVE_RETRY_ERROR_MULTIPLIER)    \
  X(MESHLET_INSUFFICIENT_RETRY_THRESHOLD)         \
  X(MESH_NORMAL_HARD_EDGE_COSINE)                 \
  X(SHADOW_LOD_ERROR_BOUND)                       \
  X(SHADOW_LOD_SMALL_MESH_MESHLETS)               \
  X(MAX_MESHLET_VERTEXES)                         \
  X(MAX_MESHLET_TRIANGLES)                        \
  X(RT_VERTEX_STRIDE_FLOATS)

  FString buildCookDigest()
  {
    FString digest;
#define ASSET_APPEND_SETTING(name) digest += utils::formatToFstring("{}={}\n", #name, name);
    ASSET_COOK_SETTINGS(ASSET_APPEND_SETTING)
#undef ASSET_APPEND_SETTING
    digest += utils::formatToFstring("ASSET_COOK_SOURCE_HASH={:#x}\n", static_cast<uint64>(ASSET_COOK_SOURCE_HASH));
    return digest;
  }

  const FString& cookDigest()
  {
    static const FString digest = buildCookDigest();
    return digest;
  }

  // Переименование с перезаписью: std::filesystem::rename поверх существующего файла ведёт себя
  // по-разному на разных реализациях, поэтому цель удаляется и попытка повторяется.
  bool replaceFile(const std::filesystem::path& tempPath, const std::filesystem::path& finalPath, FString& reason)
  {
    std::error_code renameError;
    std::filesystem::rename(tempPath, finalPath, renameError);
    if (!renameError)
      return true;

    std::error_code removeError;
    std::filesystem::remove(finalPath, removeError);
    std::filesystem::rename(tempPath, finalPath, renameError);
    if (!renameError)
      return true;

    reason = utils::formatToFstring("cannot replace {}: {}", finalPath.string(), renameError.message());
    std::error_code cleanupError;
    std::filesystem::remove(tempPath, cleanupError);
    return false;
  }

}

// ================ Пути ================
FString asset::formatBytes(uint64 bytes)
{
  constexpr double c_kilobyte = 1024.0;
  constexpr double c_megabyte = c_kilobyte * 1024.0;
  constexpr double c_gigabyte = c_megabyte * 1024.0;

  const auto value = static_cast<double>(bytes);
  if (value >= c_gigabyte)
    return utils::formatToFstring("{:.2f} GB", value / c_gigabyte);
  if (value >= c_megabyte)
    return utils::formatToFstring("{:.1f} MB", value / c_megabyte);
  if (value >= c_kilobyte)
    return utils::formatToFstring("{:.1f} KB", value / c_kilobyte);
  return utils::formatToFstring("{} B", bytes);
}

std::filesystem::path asset::cacheRootPath()
{
  const auto versionFolder = utils::formatToFstring("v{}", c_cacheFormatVersion);
  return core::getDirectoryWithExecutable() / "Resources" / ASSET_CACHE_FOLDER / versionFolder.c_str();
}

std::filesystem::path asset::cacheKindFolder(EAssetKind kind)
{
  return cacheRootPath() / (kind == EAssetKind::Scene ? "Scenes" : "Meshes");
}

std::filesystem::path asset::containerPath(EAssetKind kind, FStringView name)
{
  const auto fileName = utils::formatToFstring("{}{}", name, kind == EAssetKind::Scene ? ".dxscene" : ".dxmesh");
  return cacheKindFolder(kind) / fileName.c_str();
}

std::filesystem::path asset::textureBlobPath(uint64 key)
{
  const auto fileName = utils::formatToFstring("{:016x}.dxtex", key);
  return cacheRootPath() / "Textures" / fileName.c_str();
}

// ================ Отпечаток кухни ================
FString asset::cookSettingsDigest()
{
  return cookDigest();
}

uint64 asset::cookFingerprint()
{
  static const uint64 fingerprint = []() -> uint64
  {
    const auto& digest = cookDigest();
    return core::hashCombine(core::hashPrefix(static_cast<uint64>(ASSET_COOK_SOURCE_HASH)), core::hashBytes(digest.data(), digest.size()));
  }();
  return fingerprint;
}

// ================ Запись ================
asset::CBinaryWriter::~CBinaryWriter()
{
  abandon();
}

bool asset::CBinaryWriter::open(const std::filesystem::path& path, EAssetKind kind, const FVector<ESectionId>& sections)
{
  if (m_stream.is_open())
  {
    fail("writer is already open");
    return false;
  }
  if (sections.empty())
  {
    fail("container needs at least one section");
    return false;
  }

  m_finalPath   = path;
  m_tempPath    = path;
  m_tempPath += ".tmp";
  m_kind        = kind;
  m_plan        = sections;
  m_written.clear();
  m_nextSection = 0;
  m_inSection   = false;
  m_failed      = false;

  std::error_code dirError;
  std::filesystem::create_directories(path.parent_path(), dirError);

  m_stream.open(m_tempPath, std::ios::binary | std::ios::out | std::ios::trunc);
  if (!m_stream.is_open())
  {
    fail("cannot open the container for writing");
    return false;
  }

  // Место под заголовок и таблицу резервируется сразу: смещения секций известны до их записи, а сам
  // заголовок дописывается в finish() по известному числу секций.
  const auto reserved = static_cast<uint64>(sizeof(SCacheFileHeader)) + static_cast<uint64>(sections.size()) * sizeof(SCacheSection);
  const std::array<char, 256> zeros{};
  uint64 written = 0;
  while (written < reserved)
  {
    const auto chunk = std::min<uint64>(zeros.size(), reserved - written);
    m_stream.write(zeros.data(), static_cast<std::streamsize>(chunk));
    written += chunk;
  }
  if (!m_stream.good())
  {
    fail("cannot reserve the container header");
    abandon();
    return false;
  }

  return true;
}

bool asset::CBinaryWriter::beginSection(ESectionId id)
{
  if (m_failed)
    return false;
  if (m_inSection)
  {
    fail("the previous section is still open");
    return false;
  }
  if (m_nextSection >= m_plan.size())
  {
    fail("more sections than the container declared");
    return false;
  }
  if (m_plan[m_nextSection] != id)
  {
    fail("section order does not match the declared plan");
    return false;
  }

  const auto position = m_stream.tellp();
  if (position < 0)
  {
    fail("cannot tell the container position");
    return false;
  }

  m_currentId     = static_cast<uint32>(id);
  m_currentBytes  = 0;
  m_sectionOffset = static_cast<uint64>(position);
  m_checksum      = core::c_hashFnvOffset;
  m_inSection     = true;
  return true;
}

bool asset::CBinaryWriter::endSection()
{
  if (m_failed)
    return false;
  if (!m_inSection)
  {
    fail("no section to close");
    return false;
  }

  SCacheSection section{};
  section.id       = m_currentId;
  section.flags    = 0;
  section.offset   = m_sectionOffset;
  section.bytes    = m_currentBytes;
  section.checksum = m_checksum;
  m_written.push_back(section);

  m_inSection = false;
  ++m_nextSection;
  return true;
}

void asset::CBinaryWriter::writeRaw(const void* data, size_t bytes)
{
  if (m_failed || bytes == 0)
    return;
  if (!m_inSection)
  {
    fail("write outside of a section");
    return;
  }

  m_checksum = core::hashBytes(m_checksum, data, bytes);
  m_stream.write(static_cast<const char*>(data), static_cast<std::streamsize>(bytes));
  if (!m_stream.good())
  {
    fail("container write failed");
    return;
  }

  m_currentBytes += bytes;
}

void asset::CBinaryWriter::writeString(FStringView text)
{
  const auto bytes = static_cast<uint32>(text.size());
  writePod(bytes);
  writeRaw(text.data(), text.size());
}

void asset::CBinaryWriter::writePath(const std::filesystem::path& path)
{
  const auto text = path.generic_string();
  writeString(FStringView{text});
}

bool asset::CBinaryWriter::finish(uint64 fingerprint)
{
  if (m_failed || m_inSection || m_nextSection != m_plan.size())
  {
    if (!m_failed)
      fail("not all declared sections were written");
    abandon();
    return false;
  }

  SCacheFileHeader header{};
  header.magic           = c_cacheMagic;
  header.cookFingerprint = fingerprint;
  header.formatVersion   = c_cacheFormatVersion;
  header.kind            = static_cast<uint32>(m_kind);
  header.sectionCount    = static_cast<uint32>(m_written.size());
  header.headerBytes     = static_cast<uint32>(sizeof(SCacheFileHeader) + m_written.size() * sizeof(SCacheSection));

  m_stream.seekp(0);
  m_stream.write(reinterpret_cast<const char*>(&header), sizeof(header));
  m_stream.write(reinterpret_cast<const char*>(m_written.data()), static_cast<std::streamsize>(m_written.size() * sizeof(SCacheSection)));
  if (!m_stream.good())
  {
    fail("cannot write the container header");
    abandon();
    return false;
  }

  m_stream.close();
  if (m_stream.fail())
  {
    fail("cannot close the written container");
    abandon();
    return false;
  }

  FString reason;
  if (!replaceFile(m_tempPath, m_finalPath, reason))
  {
    m_failed = true;
    logWarning("[CACHE] ", reason);
    return false;
  }

  return true;
}

void asset::CBinaryWriter::abandon()
{
  if (m_stream.is_open())
  {
    m_stream.close();
    m_failed = true;
  }
  if (!m_tempPath.empty())
  {
    std::error_code removeError;
    std::filesystem::remove(m_tempPath, removeError);
    m_tempPath.clear();
  }
}

void asset::CBinaryWriter::fail(FStringView reason)
{
  if (!m_failed)
    logWarning("[CACHE] container writer: ", reason);
  m_failed = true;
}

// ================ Чтение ================
bool asset::CBinaryReader::open(const std::filesystem::path& path, EAssetKind expectedKind)
{
  close();

  std::error_code sizeError;
  m_fileBytes = std::filesystem::file_size(path, sizeError);
  if (sizeError)
  {
    fail("no container");
    return false;
  }

  m_stream.open(path, std::ios::binary);
  if (!m_stream.is_open())
  {
    fail("cannot open the container");
    return false;
  }
  if (m_fileBytes < sizeof(SCacheFileHeader))
  {
    fail("container is smaller than its header");
    return false;
  }

  m_stream.read(reinterpret_cast<char*>(&m_header), sizeof(m_header));
  if (m_stream.gcount() != static_cast<std::streamsize>(sizeof(m_header)))
  {
    fail("container header is truncated");
    return false;
  }
  if (m_header.magic != c_cacheMagic)
  {
    fail("container magic does not match");
    return false;
  }
  if (m_header.formatVersion != c_cacheFormatVersion)
  {
    fail(utils::formatToFstring("container format version {} does not match {}", m_header.formatVersion, c_cacheFormatVersion));
    return false;
  }
  if (m_header.kind != static_cast<uint32>(expectedKind))
  {
    fail("container holds a different asset kind");
    return false;
  }
  if (m_header.sectionCount == 0 || m_header.sectionCount > 64)
  {
    fail("container declares an implausible section count");
    return false;
  }

  const auto tableBytes = static_cast<uint64>(m_header.sectionCount) * sizeof(SCacheSection);
  if (static_cast<uint64>(m_header.headerBytes) < sizeof(SCacheFileHeader) + tableBytes || m_header.headerBytes > m_fileBytes)
  {
    fail("container header size does not match its section table");
    return false;
  }

  m_sections.resize(m_header.sectionCount);
  m_stream.read(reinterpret_cast<char*>(m_sections.data()), static_cast<std::streamsize>(tableBytes));
  if (m_stream.gcount() != static_cast<std::streamsize>(tableBytes))
  {
    fail("container section table is truncated");
    return false;
  }
  for (const auto& section : m_sections)
  {
    const bool inRange = section.offset >= m_header.headerBytes && section.bytes <= m_fileBytes &&
                         section.offset <= m_fileBytes - section.bytes;
    if (!inRange)
    {
      fail("a container section does not fit the file");
      return false;
    }
  }

  m_valid       = true;
  m_nextSection = 0;
  m_inSection   = false;
  return true;
}

void asset::CBinaryReader::close()
{
  if (m_stream.is_open())
    m_stream.close();

  m_header          = {};
  m_nextSection     = 0;
  m_inSection       = false;
  m_sectionRemaining = 0;
  m_checksum        = core::c_hashFnvOffset;
  m_valid           = false;
  m_failReason.clear();
  m_sections.clear();
}

bool asset::CBinaryReader::hasSection(ESectionId id) const noexcept
{
  for (const auto& section : m_sections)
    if (section.id == static_cast<uint32>(id))
      return true;
  return false;
}

bool asset::CBinaryReader::beginSection(ESectionId id)
{
  if (!m_valid || m_inSection)
    return false;
  if (m_nextSection >= m_sections.size())
  {
    fail("more sections were read than the container declares");
    return false;
  }

  const auto& section = m_sections[m_nextSection];
  if (section.id != static_cast<uint32>(id))
  {
    fail("section order does not match the container");
    return false;
  }

  m_stream.seekg(static_cast<std::streamoff>(section.offset));
  if (!m_stream.good())
  {
    fail("cannot seek to a container section");
    return false;
  }

  m_sectionRemaining = section.bytes;
  m_checksum         = core::c_hashFnvOffset;
  m_inSection        = true;
  return true;
}

bool asset::CBinaryReader::endSection()
{
  if (!m_valid || !m_inSection)
    return false;

  if (m_sectionRemaining != 0)
  {
    fail("a container section was not read to its end");
    return false;
  }
  if (m_checksum != m_sections[m_nextSection].checksum)
  {
    fail("container section checksum mismatch");
    return false;
  }

  m_inSection = false;
  ++m_nextSection;
  return true;
}

bool asset::CBinaryReader::seekToSection(ESectionId id)
{
  if (!m_valid || m_inSection)
    return false;

  for (size_t idx = m_nextSection; idx < m_sections.size(); ++idx)
  {
    if (m_sections[idx].id != static_cast<uint32>(id))
      continue;

    m_nextSection = static_cast<uint32>(idx);
    return true;
  }

  fail("container has no such section");
  return false;
}

bool asset::CBinaryReader::readRaw(void* data, size_t bytes)
{
  if (!m_valid || !m_inSection)
    return false;
  if (bytes > m_sectionRemaining)
  {
    fail("read past the end of a container section");
    return false;
  }
  if (bytes == 0)
    return true;

  m_stream.read(static_cast<char*>(data), static_cast<std::streamsize>(bytes));
  if (m_stream.gcount() != static_cast<std::streamsize>(bytes))
  {
    fail("container read failed");
    return false;
  }

  m_checksum = core::hashBytes(m_checksum, data, bytes);
  m_sectionRemaining -= bytes;
  return true;
}

bool asset::CBinaryReader::readString(FString& text)
{
  uint32 bytes = 0;
  if (!readPod(bytes))
    return false;
  if (bytes > m_sectionRemaining)
  {
    fail("a container string does not fit its section");
    return false;
  }

  text.resize(bytes);
  if (bytes == 0)
    return true;

  return readRaw(text.data(), bytes);
}

void asset::CBinaryReader::fail(FStringView reason)
{
  if (m_failReason.empty())
    m_failReason = FString{reason};
  m_valid = false;
}

// ================ Манифест исходников ================
bool asset::fingerprintFile(const std::filesystem::path& path, SFileFingerprint& out)
{
  std::error_code sizeError;
  const auto size = std::filesystem::file_size(path, sizeError);
  if (sizeError)
    return false;

  out.bytes = size;

  std::ifstream file(path, std::ios::binary);
  if (!file.is_open())
    return false;

  // Мелкий файл читается целиком, крупный - тремя окнами по тем же смещениям, что и in-memory версия
  // отпечатка: значения обязаны совпадать с core::contentFingerprint для того же буфера.
  if (size <= core::c_fingerprintWindowBytes * 3)
  {
    FVector<std::byte> whole(static_cast<size_t>(size));
    if (size > 0)
    {
      file.read(reinterpret_cast<char*>(whole.data()), static_cast<std::streamsize>(size));
      if (file.gcount() != static_cast<std::streamsize>(size))
        return false;
    }
    out.fingerprint = core::contentFingerprint(whole.data(), whole.size());
    return true;
  }

  constexpr size_t window = core::c_fingerprintWindowBytes;
  std::array<std::byte, window * 3> windows{};
  const auto middle = static_cast<std::streamoff>((size - window) / 2);
  const auto tail   = static_cast<std::streamoff>(size - window);

  const auto readWindow = [&](std::streamoff offset, size_t index)
  {
    file.seekg(offset);
    if (!file.good())
      return false;
    file.read(reinterpret_cast<char*>(windows.data() + index * window), static_cast<std::streamsize>(window));
    return file.gcount() == static_cast<std::streamsize>(window);
  };

  if (!readWindow(0, 0) || !readWindow(middle, 1) || !readWindow(tail, 2))
    return false;

  uint64 hash = core::hashPrefix(static_cast<uint64>(size));
  hash        = core::hashBytes(hash, windows.data(), window);
  hash        = core::hashBytes(hash, windows.data() + window, window);
  hash        = core::hashBytes(hash, windows.data() + window * 2, window);
  out.fingerprint = hash;
  return true;
}

FVector<asset::SCacheSourceFile> asset::collectSourceFiles(const std::filesystem::path& folder)
{
  FVector<SCacheSourceFile> files;

  std::error_code iteratorError;
  std::filesystem::recursive_directory_iterator current{folder, iteratorError};
  const std::filesystem::recursive_directory_iterator end;
  if (iteratorError)
    return files;

  while (current != end)
  {
    std::error_code entryError;
    if (current->is_regular_file(entryError) && !entryError)
    {
      SFileFingerprint fingerprint;
      if (fingerprintFile(current->path(), fingerprint))
      {
        std::error_code relativeError;
        auto relative = std::filesystem::relative(current->path(), folder, relativeError);
        const auto text = relativeError ? current->path().filename().string() : relative.generic_string();

        SCacheSourceFile file;
        file.path        = FString{text};
        file.bytes       = fingerprint.bytes;
        file.fingerprint = fingerprint.fingerprint;
        files.push_back(std::move(file));
      }
    }
    current.increment(iteratorError);
    if (iteratorError)
      break;
  }

  std::sort(
      files.begin(),
      files.end(),
      [](const SCacheSourceFile& lhs, const SCacheSourceFile& rhs)
      { return std::string_view{lhs.path.data(), lhs.path.size()} < std::string_view{rhs.path.data(), rhs.path.size()}; });

  return files;
}

asset::ESourceState asset::compareSourceFiles(
    const std::filesystem::path& folder,
    const FVector<SCacheSourceFile>& recorded,
    FString& reason)
{
  const auto current = collectSourceFiles(folder);
  if (current.size() != recorded.size())
  {
    reason = utils::formatToFstring("the scene folder lists {} files instead of {}", current.size(), recorded.size());
    return ESourceState::Mismatch;
  }

  for (size_t idx = 0; idx < current.size(); ++idx)
  {
    const auto& known = recorded[idx];
    const auto& now   = current[idx];
    const auto knownPath{std::string_view{known.path.data(), known.path.size()}};
    const auto nowPath{std::string_view{now.path.data(), now.path.size()}};
    if (knownPath != nowPath)
    {
      reason = utils::formatToFstring("the scene folder contents changed around {}", nowPath);
      return ESourceState::Mismatch;
    }
    if (known.bytes != now.bytes || known.fingerprint != now.fingerprint)
    {
      reason = utils::formatToFstring("source changed: {}", nowPath);
      return ESourceState::Mismatch;
    }
  }

  return ESourceState::Match;
}

// ================ Блобы текстур ================
bool asset::writeTextureBlob(
    const std::filesystem::path& path,
    uint64 key,
    const core::DecodedTextureData& texture,
    STextureBlobHeader& written,
    FString& reason)
{
  if (!texture.valid || texture.pixels.empty())
  {
    reason = "texture has no payload";
    return false;
  }

  auto tempPath = path;
  tempPath += ".tmp";

  std::error_code directoryError;
  std::filesystem::create_directories(path.parent_path(), directoryError);

  std::ofstream file(tempPath, std::ios::binary | std::ios::trunc);
  if (!file.is_open())
  {
    reason = utils::formatToFstring("cannot open {} for writing", tempPath.string());
    return false;
  }

  STextureBlobHeader header{};
  header.magic         = c_textureBlobMagic;
  header.key           = key;
  header.payloadBytes  = texture.pixels.size();
  header.formatVersion = c_cacheFormatVersion;
  header.dxgiFormat    = texture.dxgiFormat;
  header.width         = texture.width;
  header.height        = texture.height;
  header.mipLevels     = texture.mipLevels;
  // Хеш payload считается только в строгом режиме: на 1.9 ГБ текстур это лишняя секунда кухни, а
  // проверять его имеет смысл ровно тогда же, когда включена строгая проверка чтения.
#if ASSET_CACHE_VERIFY_CONTENT
  header.payloadHash = core::hashBytes(texture.pixels.data(), texture.pixels.size());
#endif

  file.write(reinterpret_cast<const char*>(&header), sizeof(header));
  file.write(reinterpret_cast<const char*>(texture.pixels.data()), static_cast<std::streamsize>(texture.pixels.size()));
  if (!file.good())
  {
    reason = utils::formatToFstring("cannot write {}", tempPath.string());
    file.close();
    std::error_code cleanupError;
    std::filesystem::remove(tempPath, cleanupError);
    return false;
  }
  file.close();

  written = header;
  return replaceFile(tempPath, path, reason);
}

bool asset::probeTextureBlob(const std::filesystem::path& path, uint64 expectedKey, STextureBlobHeader& header)
{
  std::error_code sizeError;
  const auto fileBytes = std::filesystem::file_size(path, sizeError);
  if (sizeError)
    return false;

  std::ifstream file(path, std::ios::binary);
  if (!file.is_open())
    return false;

  file.read(reinterpret_cast<char*>(&header), sizeof(header));
  if (file.gcount() != static_cast<std::streamsize>(sizeof(header)))
    return false;
  if (header.magic != c_textureBlobMagic || header.formatVersion != c_cacheFormatVersion || header.key != expectedKey)
    return false;
  if (header.payloadBytes != fileBytes - sizeof(header))
    return false;

  return true;
}

bool asset::readTextureBlob(
    const std::filesystem::path& path,
    uint64 expectedKey,
    core::DecodedTextureData& texture,
    FString& reason)
{
  std::error_code sizeError;
  const auto fileBytes = std::filesystem::file_size(path, sizeError);
  if (sizeError)
  {
    reason = "texture blob is missing";
    return false;
  }

  std::ifstream file(path, std::ios::binary);
  if (!file.is_open())
  {
    reason = "cannot open the texture blob";
    return false;
  }

  STextureBlobHeader header{};
  file.read(reinterpret_cast<char*>(&header), sizeof(header));
  if (file.gcount() != static_cast<std::streamsize>(sizeof(header)))
  {
    reason = "texture blob header is truncated";
    return false;
  }
  if (header.magic != c_textureBlobMagic)
  {
    reason = "texture blob magic does not match";
    return false;
  }
  if (header.formatVersion != c_cacheFormatVersion)
  {
    reason = utils::formatToFstring("texture blob format version {} does not match {}", header.formatVersion, c_cacheFormatVersion);
    return false;
  }
  if (header.key != expectedKey)
  {
    reason = "texture blob holds a different key";
    return false;
  }
  if (header.payloadBytes != fileBytes - sizeof(header))
  {
    reason = "texture blob payload size does not match the file";
    return false;
  }

  texture.pixels.resize(static_cast<size_t>(header.payloadBytes));
  file.read(reinterpret_cast<char*>(texture.pixels.data()), static_cast<std::streamsize>(header.payloadBytes));
  if (file.gcount() != static_cast<std::streamsize>(header.payloadBytes))
  {
    reason = "texture blob payload is truncated";
    return false;
  }

#if ASSET_CACHE_VERIFY_CONTENT
  if (header.payloadHash != 0 && header.payloadHash != core::hashBytes(texture.pixels.data(), texture.pixels.size()))
  {
    reason = "texture blob checksum mismatch";
    return false;
  }
#endif

  texture.width      = header.width;
  texture.height     = header.height;
  texture.mipLevels  = header.mipLevels;
  texture.dxgiFormat = header.dxgiFormat;
  texture.valid      = true;
  return true;
}

// ================ Инвентарь ================
asset::SCacheInventory asset::scanCache()
{
  SCacheInventory inventory;
  const auto root = cacheRootPath();

  const auto scanFolder = [](const std::filesystem::path& folder, FStringView extension, size_t& count, uint64& bytes)
  {
    std::error_code iteratorError;
    std::filesystem::directory_iterator current{folder, iteratorError};
    const std::filesystem::directory_iterator end;
    if (iteratorError)
      return;

    while (current != end)
    {
      std::error_code entryError;
      if (current->is_regular_file(entryError) && !entryError && current->path().extension().string() == extension)
      {
        ++count;
        std::error_code sizeError;
        const auto size = std::filesystem::file_size(current->path(), sizeError);
        if (!sizeError)
          bytes += size;
      }
      current.increment(iteratorError);
      if (iteratorError)
        break;
    }
  };

  scanFolder(cacheKindFolder(EAssetKind::Scene), ".dxscene", inventory.sceneContainers, inventory.sceneBytes);
  scanFolder(cacheKindFolder(EAssetKind::Mesh), ".dxmesh", inventory.meshContainers, inventory.meshBytes);
  scanFolder(cacheRootPath() / "Textures", ".dxtex", inventory.textures, inventory.textureBytes);

  std::error_code iteratorError;
  std::filesystem::directory_iterator current{root.parent_path(), iteratorError};
  const std::filesystem::directory_iterator end;
  const auto currentFolder = utils::formatToFstring("v{}", c_cacheFormatVersion);
  while (!iteratorError && current != end)
  {
    std::error_code entryError;
    if (current->is_directory(entryError) && !entryError)
    {
      const auto name = current->path().filename().string();
      const auto isVersionFolder = name.size() > 1 && name.front() == 'v';
      const bool isCurrent = name == std::string_view{currentFolder.data(), currentFolder.size()};
      if (isVersionFolder && !isCurrent)
        inventory.legacyFolders.push_back(FString{name});
    }
    current.increment(iteratorError);
  }

  return inventory;
}

FString asset::describeCacheInventory(const SCacheInventory& inventory)
{
  FString text = utils::formatToFstring(
      "v{}: {} scenes ({}), {} meshes ({}), {} textures ({})",
      c_cacheFormatVersion,
      inventory.sceneContainers,
      formatBytes(inventory.sceneBytes),
      inventory.meshContainers,
      formatBytes(inventory.meshBytes),
      inventory.textures,
      formatBytes(inventory.textureBytes));

  if (!inventory.legacyFolders.empty())
  {
    text += " | legacy: ";
    for (size_t idx = 0; idx < inventory.legacyFolders.size(); ++idx)
    {
      if (idx != 0)
        text += ", ";
      text += inventory.legacyFolders[idx];
    }
  }

  return text;
}

bool asset::isCached(EAssetKind kind, FStringView name)
{
  CBinaryReader reader;
  return reader.open(containerPath(kind, name), kind);
}

// ================ Сборка сирот ================
namespace
{
  // Ключи текстур, на которые ссылается контейнер: читается только секция Textures, остальное
  // пропускается без чтения.
  void collectReferencedKeys(const std::filesystem::path& path, asset::EAssetKind kind, FHashFlatSet<uint64>& keys)
  {
    asset::CBinaryReader reader;
    if (!reader.open(path, kind))
      return;
    if (!reader.seekToSection(asset::ESectionId::Textures) || !reader.beginSection(asset::ESectionId::Textures))
      return;

    FVector<asset::STextureBlobHeader> entries;
    if (reader.readVector(entries))
      for (const auto& entry : entries)
        keys.insert(entry.key);
  }

  void collectContainerKeys(const std::filesystem::path& folder, std::string_view extension, FHashFlatSet<uint64>& keys)
  {
    std::error_code iteratorError;
    std::filesystem::directory_iterator current{folder, iteratorError};
    const std::filesystem::directory_iterator end;
    while (!iteratorError && current != end)
    {
      std::error_code entryError;
      if (current->is_regular_file(entryError) && !entryError && current->path().extension().string() == extension)
      {
        const auto kind = extension == ".dxscene" ? asset::EAssetKind::Scene : asset::EAssetKind::Mesh;
        collectReferencedKeys(current->path(), kind, keys);
      }
      current.increment(iteratorError);
    }
  }
}

asset::SCachePruneResult asset::pruneOrphanTextureBlobs()
{
  return pruneOrphanTextureBlobs(cacheRootPath());
}

asset::SCachePruneResult asset::pruneOrphanTextureBlobs(const std::filesystem::path& root)
{
  SCachePruneResult result;

  FHashFlatSet<uint64> referenced;
  collectContainerKeys(root / "Scenes", ".dxscene", referenced);
  collectContainerKeys(root / "Meshes", ".dxmesh", referenced);

  std::error_code iteratorError;
  std::filesystem::directory_iterator current{root / "Textures", iteratorError};
  const std::filesystem::directory_iterator end;
  while (!iteratorError && current != end)
  {
    std::error_code entryError;
    const bool isBlob = current->is_regular_file(entryError) && !entryError && current->path().extension().string() == ".dxtex";
    if (isBlob)
    {
      const auto stem = current->path().stem().string();
      const auto key  = stem.size() == 16 ? std::strtoull(stem.c_str(), nullptr, 16) : 0;
      if (key != 0 && !referenced.contains(key))
      {
        std::error_code sizeError;
        const auto size = std::filesystem::file_size(current->path(), sizeError);
        std::error_code removeError;
        if (std::filesystem::remove(current->path(), removeError))
        {
          ++result.removedBlobs;
          if (!sizeError)
            result.freedBytes += size;
        }
      }
      else
        ++result.keptBlobs;
    }
    current.increment(iteratorError);
  }

  return result;
}

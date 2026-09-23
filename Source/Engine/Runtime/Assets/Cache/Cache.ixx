module;
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <type_traits>

export module Engine.Runtime.Assets.Cache;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Hash;
import Engine.Foundation.Logger;
import Engine.Foundation.RenderTypes;

export namespace asset
{
  // ================ Формат закешированного ассета ================
  //
  // Контейнер самодескриптованный: заголовок, таблица секций, дальше payload'ы секций. Указателей в
  // файле нет, только смещения от начала файла; каждая вектор-секция несёт count/stride/bytes, поэтому
  // смена раскладки структур ловится при чтении, а не тихо портит геометрию. Любой непрошедший проверку
  // файл считается промахом кэша: он никогда не ломает загрузку, максимум приводит к перекухне.

  // Магия little-endian по буквам ("DXACACHE" / "DXATEXBL"): чужой файл или файл другого назначения
  // отсекается на магии, а не читается как мусор.
  inline constexpr uint64 c_cacheMagic         = 0x4548434143415844ull; // "DXACACHE"
  inline constexpr uint64 c_textureBlobMagic   = 0x4c42584554415844ull; // "DXATEXBL"
  inline constexpr uint32 c_cacheFormatVersion = 1;

  // Типы, которые уходят в контейнер побайтово: значение без владения и косвенности. Формальные
  // is_trivially_copyable / is_trivially_copy_constructible у math::CVector не проходят - он объявляет
  // свои копирующие операции, - поэтому признаком служит тривиальный деструктор: он отсекает всё, что
  // владеет памятью (FString, FVector), и пропускает плоские value-типы движка. Раскладка таких типов
  // фиксируется static_assert'ами рядом с кодеком, а типы с паддингами пишутся по полям.
  template <typename T>
  concept CCachePackedValue = std::is_trivially_destructible_v<T> && !std::is_pointer_v<T>;

  export enum class EAssetKind : uint32
  {
    Scene = 1,
    Mesh  = 2
  };

  export enum class ESectionId : uint32
  {
    Meta       = 1,
    Sources    = 2,
    SceneGraph = 3,
    Materials  = 4,
    Geometry   = 5,
    Textures   = 6
  };

  export struct SCacheFileHeader
  {
    uint64 magic;
    uint64 cookFingerprint;
    uint32 formatVersion;
    uint32 kind;
    uint32 sectionCount;
    uint32 headerBytes;
  };
  static_assert(sizeof(SCacheFileHeader) == 32);

  export struct SCacheSection
  {
    uint32 id;
    uint32 flags;
    uint64 offset;
    uint64 bytes;
    uint64 checksum;
  };
  static_assert(sizeof(SCacheSection) == 32);

  export struct STextureBlobHeader
  {
    uint64 magic;
    uint64 key;
    uint64 payloadBytes;
    uint64 payloadHash;
    uint32 formatVersion;
    uint32 dxgiFormat;
    uint32 width;
    uint32 height;
    uint32 mipLevels;
    uint32 reserved;
  };
  static_assert(sizeof(STextureBlobHeader) == 56);

  // Запись манифеста исходников; за ней идут pathBytes байт UTF-8 пути. Размер времени записи тут нет
  // намеренно: валидность решает сэмплированный отпечаток содержимого, а mtime сделал бы контейнер
  // недетерминированным (перекопирование ассетов меняет его, не меняя содержимого).
  export struct SCacheFileEntry
  {
    uint64 bytes;
    uint64 fingerprint;
    uint32 pathBytes;
    uint32 reserved;
  };
  static_assert(sizeof(SCacheFileEntry) == 24);

  export struct SCacheMeta
  {
    uint64 meshletCount;
    uint64 textureCount;
    uint64 textureBytes;
    uint64 meshCount;
    uint64 materialCount;
  };
  static_assert(sizeof(SCacheMeta) == 40);

  // ================ Пути ================
  export FString formatBytes(uint64 bytes);
  export std::filesystem::path cacheRootPath();
  export std::filesystem::path cacheKindFolder(EAssetKind kind);
  export std::filesystem::path containerPath(EAssetKind kind, FStringView name);
  export std::filesystem::path textureBlobPath(uint64 key);

  // ================ Отпечаток кухни ================
  // Значения всех настроек, влияющих на результат кухни, в одном читаемом списке: и в отпечаток, и в
  // Meta-секцию контейнера (чтобы в логе и в hex-дампе файла было видно, чем он приготовлен).
  export FString cookSettingsDigest();
  export uint64 cookFingerprint();

  // ================ Запись ================
  export class CBinaryWriter
  {
  public:
    CBinaryWriter() = default;
    ~CBinaryWriter();

    CBinaryWriter(const CBinaryWriter&)            = delete;
    CBinaryWriter& operator=(const CBinaryWriter&) = delete;

    // Список секций задаётся на открытии: места под заголовок и таблицу резервируются сразу, поэтому
    // смещения секций стабильны, а пропущенная секция обнаруживается на endSection.
    bool open(const std::filesystem::path& path, EAssetKind kind, const FVector<ESectionId>& sections);
    bool beginSection(ESectionId id);
    bool endSection();

    // Дописывает заголовок и таблицу секций, закрывает файл и переименовывает временный в целевой.
    bool finish(uint64 cookFingerprint);
    void abandon();

    void writeRaw(const void* data, size_t bytes);
    void writeString(FStringView text);
    void writePath(const std::filesystem::path& path);

    template <typename T>
      requires CCachePackedValue<T>
    void writePod(const T& value)
    {
      writeRaw(&value, sizeof(T));
    }

    template <typename T>
      requires CCachePackedValue<T>
    void writeVector(const FVector<T>& values)
    {
      writePod(static_cast<uint64>(values.size()));
      const uint32 stride = sizeof(T);
      writePod(stride);
      writeRaw(values.data(), values.size() * sizeof(T));
    }

    uint64 sectionBytes() const noexcept { return m_currentBytes; }
    bool ok() const noexcept { return !m_failed; }

  private:
    void fail(FStringView reason);

    std::fstream m_stream;
    std::filesystem::path m_tempPath;
    std::filesystem::path m_finalPath;
    FVector<ESectionId> m_plan;
    FVector<SCacheSection> m_written;
    uint32 m_nextSection  = 0;
    uint32 m_currentId    = 0;
    uint64 m_currentBytes = 0;
    uint64 m_sectionOffset = 0;
    uint64 m_checksum     = 0;
    EAssetKind m_kind     = EAssetKind::Scene;
    bool m_inSection      = false;
    bool m_failed         = false;
  };

  // ================ Чтение ================
  export class CBinaryReader
  {
  public:
    CBinaryReader() = default;

    CBinaryReader(const CBinaryReader&)            = delete;
    CBinaryReader& operator=(const CBinaryReader&) = delete;

    bool open(const std::filesystem::path& path, EAssetKind expectedKind);
    void close();

    bool valid() const noexcept { return m_valid; }
    const SCacheFileHeader& header() const noexcept { return m_header; }
    bool hasSection(ESectionId id) const noexcept;

    // Секции читаются строго по порядку: payload лежит в файле подряд, и checksum считается по
    // прочитанным байтам.
    bool beginSection(ESectionId id);
    bool endSection();

    // Пропуск всего до указанной секции без чтения её содержимого: нужно тем, кто инспектирует
    // контейнер (например, сборщику сирот), а не загружает ассет.
    bool seekToSection(ESectionId id);

    bool readRaw(void* data, size_t bytes);
    bool readString(FString& text);

    template <typename T>
      requires CCachePackedValue<T>
    bool readPod(T& value)
    {
      return readRaw(&value, sizeof(T));
    }

    template <typename T>
      requires CCachePackedValue<T>
    bool readVector(FVector<T>& values)
    {
      uint64 count = 0;
      if (!readPod(count))
        return false;
      uint32 stride = 0;
      if (!readPod(stride))
        return false;
      if (stride != sizeof(T))
      {
        fail("element stride does not match the layout this build writes");
        return false;
      }
      if (count > m_sectionRemaining / sizeof(T))
      {
        fail("element count does not fit the section");
        return false;
      }

      values.resize(static_cast<size_t>(count));
      return readRaw(values.data(), values.size() * sizeof(T));
    }

    const FString& failReason() const noexcept { return m_failReason; }

  private:
    void fail(FStringView reason);

    std::ifstream m_stream;
    SCacheFileHeader m_header{};
    FVector<SCacheSection> m_sections;
    FString m_failReason;
    uint64 m_fileBytes        = 0;
    uint64 m_sectionRemaining = 0;
    uint64 m_checksum         = 0;
    uint32 m_nextSection      = 0;
    bool m_inSection          = false;
    bool m_valid              = false;
  };

  // ================ Манифест исходников ================
  export struct SFileFingerprint
  {
    uint64 bytes{0};
    uint64 fingerprint{0};
  };

  export bool fingerprintFile(const std::filesystem::path& path, SFileFingerprint& out);

  export struct SCacheSourceFile
  {
    FString path; // относительный, со слэшами вперёд
    uint64 bytes{0};
    uint64 fingerprint{0};
  };

  // Все обычные файлы папки рекурсивно: сцена описывается своим каталогом целиком, поэтому правка,
  // добавление или удаление любого файла в нём автоматически инвалидирует контейнер.
  export FVector<SCacheSourceFile> collectSourceFiles(const std::filesystem::path& folder);

  export enum class ESourceState : uint8
  {
    Match,     // содержимое исходников то же (время записи не проверяется: перекопирование файлов
               // с новыми mtime не повод перекухивать ассет)
    Mismatch   // исходники изменились, нужна перекухня
  };

  export ESourceState compareSourceFiles(const std::filesystem::path& folder, const FVector<SCacheSourceFile>& recorded, FString& reason);

  // ================ Блобы текстур ================
  // Записывает блоб и отдаёт его заголовок: контейнер складывает те же поля в свою таблицу текстур,
  // чтобы при чтении можно было сверить блоб без его открытия.
  export bool writeTextureBlob(
      const std::filesystem::path& path,
      uint64 key,
      const core::DecodedTextureData& texture,
      STextureBlobHeader& written,
      FString& reason);
  export bool readTextureBlob(const std::filesystem::path& path, uint64 expectedKey, core::DecodedTextureData& texture, FString& reason);
  // Заголовок без payload'а: по нему кухня решает, переиспользовать ли уже декодированную текстуру, не
  // читая её байты.
  export bool probeTextureBlob(const std::filesystem::path& path, uint64 expectedKey, STextureBlobHeader& header);

  // ================ Инвентарь ================
  export struct SCacheInventory
  {
    size_t sceneContainers{0};
    size_t meshContainers{0};
    size_t textures{0};
    uint64 sceneBytes{0};
    uint64 meshBytes{0};
    uint64 textureBytes{0};
    FVector<FString> legacyFolders;
  };

  export SCacheInventory scanCache();
  export FString describeCacheInventory(const SCacheInventory& inventory);
  export bool isCached(EAssetKind kind, FStringView name);

  // Сборка сирот: блобы текстур, на которые не ссылается ни один контейнер (например, остались от
  // перекухни изменившейся сцены). Файлы с нечитаемым именем не удаляются никогда.
  export struct SCachePruneResult
  {
    size_t removedBlobs{0};
    size_t keptBlobs{0};
    uint64 freedBytes{0};
  };

  export SCachePruneResult pruneOrphanTextureBlobs();

  // Тот же сборщик для произвольного корня кэша (тесты и оффлайн-обслуживание).
  export SCachePruneResult pruneOrphanTextureBlobs(const std::filesystem::path& root);
}

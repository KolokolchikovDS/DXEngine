module;
#include <cstdint>
#include <cstring>
#include <map>
#include <unordered_map>
#include <vector>
#include <fstream>
module Engine.Runtime.Assets.Tools.TTFParser;

import Engine.Foundation.Logger;

namespace asset
{
  namespace ttf
  {
    void get4b_be(void* dst, const char* src);
    void get4b_le(void* dst, const char* src);
    void get8b_be(void* dst, const char* src);
    void get8b_le(void* dst, const char* src);
    void get2b_be(void* dst, const char* src);
    void get2b_le(void* dst, const char* src);
    void get1b(void* dst, const char* src);
    float to_2_14_float(int16 value);

    using TTF_FONT_MEM_CPY = void(*)(void*, const char*);

    thread_local TTF_FONT_MEM_CPY g_get2b;
    thread_local TTF_FONT_MEM_CPY g_get4b;
    thread_local TTF_FONT_MEM_CPY g_get8b;
    thread_local uint32 g_littleEndianTest = 0x01234567;
    thread_local bool g_endianTested        = false;

    struct Flags
    {
      bool xDual{};
      bool yDual{};
      bool xShort{};
      bool yShort{};
      bool repeat{};
      bool offCurve{};
    };

    enum COMPOUND_GLYPH_FLAGS : uint16
    {
      ARG_1_AND_2_ARE_WORDS     = 0x0001,
      ARGS_ARE_XY_VALUES        = 0x0002,
      ROUND_XY_TO_GRID          = 0x0004,
      WE_HAVE_A_SCALE           = 0x0008,
      MORE_COMPONENTS           = 0x0020,
      WE_HAVE_AN_X_AND_Y_SCALE  = 0x0040,
      WE_HAVE_A_TWO_BY_TWO      = 0x0080,
      WE_HAVE_INSTRUCTIONS      = 0x0100,
      USE_MY_METRICS            = 0x0200,
      OVERLAP_COMPOUND          = 0x0400,
      SCALED_COMPONENT_OFFSET   = 0x0800,
      UNSCALED_COMPONENT_OFFSET = 0x1000
    };

    struct TTFHeader
    {
      uint32 version{};
      uint16 numTables{};
      uint16 searchRange{};
      uint16 entrySelector{};
      uint16 rangeShift{};

      uint32 parse(const char* data, uint32 offset);
    };

    struct TableEntry
    {
      uint32 tag{};
      char tagstr[5]{};
      uint32 checkSum{};
      uint32 offsetPos{};
      uint32 length{};

      uint32 parse(const char* data, uint32 offset);
    };

    struct HeadTable
    {
      float tableVersion{};
      float fontRevision{};
      uint32 checkSumAdjustment{};
      uint32 magicNumber{}; // 0x5F0F3CF5
      uint16 flags{};
      uint16 unitsPerEm{};
      int64 createdDate{};
      int64 modifiedData{};
      int16 xMin{};
      int16 yMin{};
      int16 xMax{};
      int16 yMax{};
      uint16 macStyle{};
      uint16 lowestRecPPEM{};
      int16 fontDirectionHintl{};
      int16 indexToLocFormat{};
      int16 glyphDataFormat{};

      uint32 parse(const char* data, uint32 offset);
    };

    struct MaximumProfile
    {
      float version{};
      uint16 numGlyphs{};
      uint16 maxPoints{};
      uint16 maxContours{};
      uint16 maxCompositePoints{};
      uint16 maxCompositeContours{};
      uint16 maxZones{};
      uint16 maxTwilightPoints{};
      uint16 maxStorage{};
      uint16 maxFunctionDefs{};
      uint16 maxInstructionDefs{};
      uint16 maxStackElements{};
      uint16 maxSizeOfInstructions{};
      uint16 maxComponentElements{};
      uint16 maxComponentDepth{};

      uint32 parse(const char* data, uint32 offset);
    };

    struct NameValue
    {
      uint16 platformID{};
      uint16 encodingID{};
      uint16 languageID{};
      uint16 nameID{};
      uint16 length{};
      uint16 offset_value{};

      uint32 parse(const char* data, uint32 offset);
    };

    struct NameTable
    {
      uint16 format{};
      uint16 count{};
      uint16 stringOffset{};
      FVector<NameValue> nameRecord;

      uint32 parse(
          const char* data,
          uint32 offset,
          FHashMap<uint64, FVector<FString>>& names,
          uint16 max_number_of_names = 25);
    };

    struct HHEATable
    {
      uint16 majorVersion{};
      uint16 minorVersion{};
      int16 Ascender{};
      int16 Descender{};
      int16 LineGap{};
      uint16 advanceWidthMax{};
      int16 minLeftSideBearing{};
      int16 minRightSideBearing{};
      int16 xMaxExtent{};
      int16 caretSlopeRise{};
      int16 caretSlopeRun{};
      int16 caretOffset{};
      int16 metricDataFormat{};
      uint16 numberOfHMetrics{};

      uint32 parse(const char* data, uint32 offset);
    };

    // --- Byte-swapping helpers (big / little endian) ---

    void get4b_be(void* dst, const char* src)
    {
      auto* d = static_cast<uint8*>(dst);
      d[0] = static_cast<uint8>(src[0]);
      d[1] = static_cast<uint8>(src[1]);
      d[2] = static_cast<uint8>(src[2]);
      d[3] = static_cast<uint8>(src[3]);
    }

    void get4b_le(void* dst, const char* src)
    {
      auto* d = static_cast<uint8*>(dst);
      d[0] = static_cast<uint8>(src[3]);
      d[1] = static_cast<uint8>(src[2]);
      d[2] = static_cast<uint8>(src[1]);
      d[3] = static_cast<uint8>(src[0]);
    }

    void get8b_be(void* dst, const char* src)
    {
      auto* d = static_cast<uint8*>(dst);
      for (int32 idx = 0; idx < 8; ++idx)
        d[idx] = static_cast<uint8>(src[idx]);
    }

    void get8b_le(void* dst, const char* src)
    {
      auto* d = static_cast<uint8*>(dst);
      for (int32 idx = 0; idx < 8; ++idx)
        d[idx] = static_cast<uint8>(src[7 - idx]);
    }

    void get2b_be(void* dst, const char* src)
    {
      auto* d = static_cast<uint8*>(dst);
      d[0] = static_cast<uint8>(src[0]);
      d[1] = static_cast<uint8>(src[1]);
    }

    void get2b_le(void* dst, const char* src)
    {
      auto* d = static_cast<uint8*>(dst);
      d[0] = static_cast<uint8>(src[1]);
      d[1] = static_cast<uint8>(src[0]);
    }

    void get1b(void* dst, const char* src)
    {
      static_cast<uint8*>(dst)[0] = static_cast<uint8>(src[0]);
    }

    float to_2_14_float(int16 value)
    {
      return (static_cast<float>(value & 0x3fff) / static_cast<float>(1 << 14))
           + static_cast<float>(-2 * ((value >> 15) & 0x1) + ((value >> 14) & 0x1));
    }

    // --- Table parsing ---

    uint32 TTFHeader::parse(const char* data, uint32 offset)
    {
      g_get4b(&version, data + offset);
      offset += static_cast<uint32>(sizeof(uint32));
      g_get2b(&numTables, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      offset += static_cast<uint32>(sizeof(uint16)) * 3;
      return offset;
    }

    uint32 TableEntry::parse(const char* data, uint32 offset)
    {
      g_get4b(&tag, data + offset);
      std::memcpy(tagstr, data + offset, sizeof(uint32));
      tagstr[4] = '\0';
      offset += static_cast<uint32>(sizeof(uint32));
      g_get4b(&checkSum, data + offset);
      offset += static_cast<uint32>(sizeof(uint32));
      g_get4b(&offsetPos, data + offset);
      offset += static_cast<uint32>(sizeof(uint32));
      g_get4b(&length, data + offset);
      offset += static_cast<uint32>(sizeof(uint32));
      return offset;
    }

    uint32 HeadTable::parse(const char* data, uint32 offset)
    {
      g_get4b(&tableVersion, data + offset);
      offset += static_cast<uint32>(sizeof(uint32));
      g_get4b(&fontRevision, data + offset);
      offset += static_cast<uint32>(sizeof(uint32));
      g_get4b(&checkSumAdjustment, data + offset);
      offset += static_cast<uint32>(sizeof(uint32));
      g_get4b(&magicNumber, data + offset);
      offset += static_cast<uint32>(sizeof(uint32));
      g_get2b(&flags, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&unitsPerEm, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get8b(&createdDate, data + offset);
      offset += static_cast<uint32>(sizeof(int64));
      g_get8b(&modifiedData, data + offset);
      offset += static_cast<uint32>(sizeof(int64));
      g_get2b(&xMin, data + offset);
      offset += static_cast<uint32>(sizeof(int16));
      g_get2b(&yMin, data + offset);
      offset += static_cast<uint32>(sizeof(int16));
      g_get2b(&xMax, data + offset);
      offset += static_cast<uint32>(sizeof(int16));
      g_get2b(&yMax, data + offset);
      offset += static_cast<uint32>(sizeof(int16));
      g_get2b(&macStyle, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&lowestRecPPEM, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&fontDirectionHintl, data + offset);
      offset += static_cast<uint32>(sizeof(int16));
      g_get2b(&indexToLocFormat, data + offset);
      offset += static_cast<uint32>(sizeof(int16));
      g_get2b(&glyphDataFormat, data + offset);
      offset += static_cast<uint32>(sizeof(int16));
      return offset;
    }

    uint32 MaximumProfile::parse(const char* data, uint32 offset)
    {
      g_get4b(&version, data + offset);
      offset += static_cast<uint32>(sizeof(uint32));
      g_get2b(&numGlyphs, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&maxPoints, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&maxContours, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&maxCompositePoints, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&maxCompositeContours, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&maxZones, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&maxTwilightPoints, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&maxStorage, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&maxFunctionDefs, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&maxInstructionDefs, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&maxStackElements, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&maxSizeOfInstructions, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&maxComponentElements, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&maxComponentDepth, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      return offset;
    }

    uint32 NameValue::parse(const char* data, uint32 offset)
    {
      g_get2b(&platformID, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&encodingID, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&languageID, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&nameID, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&length, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&offset_value, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      return offset;
    }

    uint32 NameTable::parse(
        const char* data,
        uint32 offset,
        FHashMap<uint64, FVector<FString>>& names,
        uint16 max_number_of_names)
    {
      const uint32 offset_start = offset;

      g_get2b(&format, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&count, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&stringOffset, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));

      nameRecord.resize(count);
      for (uint16 i = 0; i < count; ++i)
      {
        offset = nameRecord[i].parse(data, offset);

        if (nameRecord[i].nameID >= max_number_of_names)
          continue;

        std::vector<char> temp_buffer(static_cast<size_t>(nameRecord[i].length));

        std::memcpy(
            temp_buffer.data(),
            data + offset_start + stringOffset + nameRecord[i].offset_value,
            static_cast<size_t>(nameRecord[i].length));

        uint16 string_length = nameRecord[i].length;

        const bool is_wide = (string_length > 0 && temp_buffer[0] == 0);

        if (is_wide)
        {
          string_length = static_cast<uint16>(string_length >> 1);
          for (uint16 j = 0; j < string_length; ++j)
          {
            temp_buffer[j] = temp_buffer[static_cast<size_t>(j) * 2 + 1];
          }
        }

        const uint64 current_name_record_index =
            (static_cast<uint64>(nameRecord[i].platformID) << 32) |
            (static_cast<uint64>(nameRecord[i].encodingID) << 16) |
             static_cast<uint64>(nameRecord[i].languageID);

        auto& current_name_record_vec = names[current_name_record_index];

        if (current_name_record_vec.size() <= static_cast<size_t>(nameRecord[i].nameID))
        {
          uint16 new_size = static_cast<uint16>(
              (nameRecord[i].nameID + 1 > max_number_of_names)
                  ? nameRecord[i].nameID + 1
                  : max_number_of_names);
          if (new_size <= nameRecord[i].nameID)
            new_size = static_cast<uint16>(nameRecord[i].nameID + 1);

          current_name_record_vec.resize(static_cast<size_t>(new_size));
        }

        current_name_record_vec[nameRecord[i].nameID].assign(
            temp_buffer.data(), static_cast<size_t>(string_length));
      }
      return offset;
    }

    uint32 HHEATable::parse(const char* data, uint32 offset)
    {
      g_get2b(&majorVersion, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&minorVersion, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&Ascender, data + offset);
      offset += static_cast<uint32>(sizeof(int16));
      g_get2b(&Descender, data + offset);
      offset += static_cast<uint32>(sizeof(int16));
      g_get2b(&LineGap, data + offset);
      offset += static_cast<uint32>(sizeof(int16));
      g_get2b(&advanceWidthMax, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      g_get2b(&minLeftSideBearing, data + offset);
      offset += static_cast<uint32>(sizeof(int16));
      g_get2b(&minRightSideBearing, data + offset);
      offset += static_cast<uint32>(sizeof(int16));
      g_get2b(&xMaxExtent, data + offset);
      offset += static_cast<uint32>(sizeof(int16));
      g_get2b(&caretSlopeRise, data + offset);
      offset += static_cast<uint32>(sizeof(int16));
      g_get2b(&caretSlopeRun, data + offset);
      offset += static_cast<uint32>(sizeof(int16));
      g_get2b(&caretOffset, data + offset);
      offset += static_cast<uint32>(sizeof(int16));
      offset += static_cast<uint32>(sizeof(int16)) * 4;
      g_get2b(&metricDataFormat, data + offset);
      offset += static_cast<uint32>(sizeof(int16));
      g_get2b(&numberOfHMetrics, data + offset);
      offset += static_cast<uint32>(sizeof(uint16));
      return offset;
    }

    // --- FontNameData helpers ---

    uint64 TTFFontData::FontNameData::to_uint64() const
    {
      return (static_cast<uint64>(platformID) << 32) |
             (static_cast<uint64>(encodingID) << 16) |
              static_cast<uint64>(languageID);
    }

    void TTFFontData::FontNameData::from_uint64(uint64 _value)
    {
      platformID = static_cast<uint16>((_value >> 32) & 0xFFFF);
      encodingID = static_cast<uint16>((_value >> 16) & 0xFFFF);
      languageID = static_cast<uint16>(_value & 0xFFFF);
    }

    // --- File loading ---

    int8 parse_file(const char* file_name, TTFFontData* font_data)
    {
      std::ifstream file(file_name, std::ifstream::binary);
      if (!file)
      {
        logError("File ", file_name, " not exist.");
        return -1;
      }

      file.seekg(0, std::ios::end);
      const auto file_size = static_cast<size_t>(file.tellg());
      file.seekg(0, std::ios::beg);

      FString data_str;
      data_str.resize(file_size);
      file.read(data_str.data(), static_cast<std::streamsize>(file_size));
      file.close();

      return parse_data(data_str.data(), font_data);
    }

    // --- Main parser ---

    int8 parse_data(const char* data, TTFFontData* font_data)
    {
      if (!g_endianTested)
      {
        if (*reinterpret_cast<const uint8*>(&g_littleEndianTest) == 0x67)
        {
          g_get2b = get2b_le;
          g_get4b = get4b_le;
          g_get8b = get8b_le;
        }
        else
        {
          g_get2b = get2b_be;
          g_get4b = get4b_be;
          g_get8b = get8b_be;
        }
        g_endianTested = true;
      }

      uint32 ptr = 0;
      TTFHeader header;
      ptr = header.parse(data, ptr);

      FHashMap<FString, TableEntry> table_map;
      for (uint16 i = 0; i < header.numTables; ++i)
      {
        TableEntry te;
        ptr                  = te.parse(data, ptr);
        table_map[te.tagstr] = te;
      }

      auto head_table_entry = table_map.find("head");
      if (head_table_entry == table_map.end())
        return -2;
      HeadTable head_table;
      ptr = head_table.parse(data, head_table_entry->second.offsetPos);

      auto maxp_table_entry = table_map.find("maxp");
      if (maxp_table_entry == table_map.end())
        return -2;
      MaximumProfile max_profile;
      max_profile.parse(data, maxp_table_entry->second.offsetPos);

      auto name_table_entry = table_map.find("name");
      if (name_table_entry == table_map.end())
        return -2;
      NameTable name_table;
      name_table.parse(data, name_table_entry->second.offsetPos, font_data->name_table);

      for (const auto& name_table_iterator : font_data->name_table)
      {
        TTFFontData::FontNameData font_name_data;
        font_name_data.from_uint64(name_table_iterator.first);
        font_name_data.font_family = name_table_iterator.second[1];
        font_name_data.font_style  = name_table_iterator.second[2];
        font_data->font_names.emplace_back(font_name_data);
      }

      auto loca_table_entry = table_map.find("loca");
      if (loca_table_entry == table_map.end())
        return -2;

      FVector<uint32> glyph_index(static_cast<size_t>(max_profile.numGlyphs));
      uint32 end_of_glyf = 0;

      if (head_table.indexToLocFormat == 0)
      {
        uint32 byte_offset = loca_table_entry->second.offsetPos;
        for (uint16 i = 0; i < max_profile.numGlyphs; ++i, byte_offset += static_cast<uint32>(sizeof(uint16)))
        {
          g_get2b(&glyph_index[i], data + byte_offset);
          glyph_index[i] = glyph_index[i] << 1;
        }
        g_get2b(&end_of_glyf, data + byte_offset);
        end_of_glyf = end_of_glyf << 1;
      }
      else
      {
        uint32 byte_offset = loca_table_entry->second.offsetPos;
        for (uint16 i = 0; i < max_profile.numGlyphs; ++i, byte_offset += static_cast<uint32>(sizeof(uint32)))
        {
          g_get4b(&glyph_index[i], data + byte_offset);
        }
        g_get4b(&end_of_glyf, data + byte_offset);
      }

      auto cmap_table_entry = table_map.find("cmap");
      if (cmap_table_entry == table_map.end())
        return -2;

      uint32 cmap_offset = cmap_table_entry->second.offsetPos + static_cast<uint32>(sizeof(uint16));
      uint16 cmap_num_tables = 0;
      g_get2b(&cmap_num_tables, data + cmap_offset);
      cmap_offset += static_cast<uint32>(sizeof(uint16));

      std::map<uint32, uint16> glyph_map;
      std::map<uint16, uint32> glyph_reverse_map;

      const auto parseCmapFormat4 = [&](uint32 subtableBase) -> bool
      {
        uint32 subtable_offset = subtableBase + static_cast<uint32>(sizeof(uint16)) * 2;

        uint16 language = 0, segCountX2 = 0;
        g_get2b(&language, data + subtable_offset);
        subtable_offset += static_cast<uint32>(sizeof(uint16));
        g_get2b(&segCountX2, data + subtable_offset);
        subtable_offset += static_cast<uint32>(sizeof(uint16));
        subtable_offset += static_cast<uint32>(sizeof(uint16)) * 3;

        const uint16 segCount = static_cast<uint16>(segCountX2 >> 1);
        FVector<uint16> endCount(static_cast<size_t>(segCount));
        FVector<uint16> startCount(static_cast<size_t>(segCount));
        FVector<uint16> idRangeOffset(static_cast<size_t>(segCount));
        FVector<int16> idDelta(static_cast<size_t>(segCount));

        for (uint16 j = 0; j < segCount; ++j)
        {
          g_get2b(&endCount[j], data + subtable_offset);
          subtable_offset += static_cast<uint32>(sizeof(uint16));
        }
        subtable_offset += static_cast<uint32>(sizeof(uint16));

        for (uint16 j = 0; j < segCount; ++j)
        {
          g_get2b(&startCount[j], data + subtable_offset);
          g_get2b(&idDelta[j], data + subtable_offset + static_cast<uint32>(sizeof(uint16)) * segCount);
          g_get2b(&idRangeOffset[j], data + subtable_offset + static_cast<uint32>(sizeof(uint16)) * segCount * 2);

          if (idRangeOffset[j] == 0)
          {
            for (uint32 k = startCount[j]; k <= static_cast<uint32>(endCount[j]); ++k)
            {
              const auto mapped = static_cast<uint16>(static_cast<int32>(k) + idDelta[j]);
              glyph_map[k]             = mapped;
              glyph_reverse_map[mapped] = k;
            }
          }
          else
          {
            const uint32 glyph_address_offset =
                subtable_offset + static_cast<uint32>(sizeof(uint16)) * segCount * 2;

            for (uint32 k = startCount[j]; k <= static_cast<uint32>(endCount[j]); ++k)
            {
              const uint32 glyph_address_index_offset =
                  idRangeOffset[j] + 2 * (k - startCount[j]) + glyph_address_offset;

              uint16& glyph_map_value = glyph_map[k];
              g_get2b(&glyph_map_value, data + glyph_address_index_offset);
              glyph_map_value = static_cast<uint16>(static_cast<int32>(glyph_map_value) + idDelta[j]);
              glyph_reverse_map[glyph_map_value] = k;
            }
          }
          subtable_offset += static_cast<uint32>(sizeof(uint16));
        }
        return true;
      };

      const auto parseCmapFormat12 = [&](uint32 subtableBase) -> bool
      {
        uint32 subtable_offset = subtableBase + static_cast<uint32>(sizeof(uint16)) * 2;

        uint32 length = 0, language = 0, numGroups = 0;
        g_get4b(&length, data + subtable_offset);
        subtable_offset += static_cast<uint32>(sizeof(uint32));
        g_get4b(&language, data + subtable_offset);
        subtable_offset += static_cast<uint32>(sizeof(uint32));
        g_get4b(&numGroups, data + subtable_offset);
        subtable_offset += static_cast<uint32>(sizeof(uint32));

        for (uint32 group = 0; group < numGroups; ++group)
        {
          uint32 startCharCode = 0, endCharCode = 0, startGlyphID = 0;
          g_get4b(&startCharCode, data + subtable_offset);
          subtable_offset += static_cast<uint32>(sizeof(uint32));
          g_get4b(&endCharCode, data + subtable_offset);
          subtable_offset += static_cast<uint32>(sizeof(uint32));
          g_get4b(&startGlyphID, data + subtable_offset);
          subtable_offset += static_cast<uint32>(sizeof(uint32));

          for (uint32 k = startCharCode; k <= endCharCode; ++k)
          {
            const auto mapped = static_cast<uint16>(startGlyphID + (k - startCharCode));
            glyph_map[k]             = mapped;
            glyph_reverse_map[mapped] = k;
          }
        }
        return true;
      };

      bool parsed_format4  = false;
      bool parsed_format12 = false;
      for (uint16 i = 0; i < cmap_num_tables; ++i)
      {
        uint16 platformID = 0, encodingID = 0;
        uint32 cmap_subtable_offset = 0;
        g_get2b(&platformID, data + cmap_offset);
        cmap_offset += static_cast<uint32>(sizeof(uint16));
        g_get2b(&encodingID, data + cmap_offset);
        cmap_offset += static_cast<uint32>(sizeof(uint16));
        g_get4b(&cmap_subtable_offset, data + cmap_offset);
        cmap_offset += static_cast<uint32>(sizeof(uint32));

        const uint32 subtableBase = cmap_table_entry->second.offsetPos + cmap_subtable_offset;
        uint16 format = 0;
        g_get2b(&format, data + subtableBase);

        if (format == 12 && !parsed_format12 &&
            ((platformID == 3 && encodingID == 10) || (platformID == 0 && encodingID == 4) || (platformID == 0 && encodingID == 6)))
        {
          parsed_format12 = parseCmapFormat12(subtableBase);
        }
        else if (format == 4 && !parsed_format4 && ((platformID == 0 && encodingID == 3) || (platformID == 3 && encodingID == 1)))
        {
          parsed_format4 = parseCmapFormat4(subtableBase);
        }
      }

      const bool valid_cmap_table = parsed_format4 || parsed_format12;
      if (!valid_cmap_table)
        logError("ttf-parser: No valid cmap table found");

      HHEATable hhea_table;
      auto hhea_table_entry = table_map.find("hhea");
      if (hhea_table_entry == table_map.end())
        return -2;
      [[maybe_unused]] const uint32 hhea_offset =
          hhea_table.parse(data, hhea_table_entry->second.offsetPos);

      auto glyf_table_entry = table_map.find("glyf");
      if (glyf_table_entry == table_map.end())
        return -2;
      const uint32 glyf_offset = glyf_table_entry->second.offsetPos;

      auto kern_table_entry = table_map.find("kern");
      uint32 kern_offset = 0;
      if (kern_table_entry != table_map.end())
        kern_offset = kern_table_entry->second.offsetPos;

      auto hmtx_table_entry = table_map.find("hmtx");
      if (hmtx_table_entry == table_map.end())
        return -2;
      const uint32 hmtx_offset = hmtx_table_entry->second.offsetPos;
      uint16 last_glyph_advance_width = 0;

      const uint16 contour_alloc =
          (max_profile.maxContours < 4096) ? max_profile.maxContours : static_cast<uint16>(4096);
      FVector<FVector<uint16>> point_index(static_cast<size_t>(contour_alloc));
      FVector<uint16> points_per_contour(static_cast<size_t>(contour_alloc));

      if (!max_profile.numGlyphs)
        return -1;

      FVector<bool> glyph_loaded(static_cast<size_t>(max_profile.numGlyphs), false);

      // Parsed outlines are cached per glyph id; every cmap codepoint referencing a glyph id
      // receives a copy, since multiple codepoints often share a single glyph id.
      std::map<uint16, Glyph> parsed_glyphs;

      auto parse_glyph = [&](uint16 i, auto&& self) -> int8
      {
        if (glyph_loaded[i])
          return 1;

        Glyph& current_glyph = parsed_glyphs[i];
        current_glyph.glyph_index = static_cast<int16>(i);
        current_glyph.character   = i;

        if (i < hhea_table.numberOfHMetrics)
        {
          g_get2b(&current_glyph.advance_width,
                data + hmtx_offset + static_cast<uint32>(i) * static_cast<uint32>(sizeof(uint32)));
          last_glyph_advance_width = current_glyph.advance_width;
          g_get2b(&current_glyph.left_side_bearing,
                data + hmtx_offset + static_cast<uint32>(i) * static_cast<uint32>(sizeof(uint32))
                     + static_cast<uint32>(sizeof(uint16)));
        }
        else
        {
          current_glyph.advance_width = last_glyph_advance_width;
        }

        if (i != static_cast<uint16>(max_profile.numGlyphs - 1) &&
            glyph_index[i] == glyph_index[static_cast<size_t>(i) + 1])
        {
          glyph_loaded[i] = true;
          return -1;
        }

        if (glyph_index[i] >= end_of_glyf)
          return -1;

        uint32 current_offset = glyf_offset + glyph_index[i];

        g_get2b(&current_glyph.num_contours, data + current_offset);
        current_offset += static_cast<uint32>(sizeof(int16));
        g_get2b(&current_glyph.bounding_box[0], data + current_offset);
        current_offset += static_cast<uint32>(sizeof(int16));
        g_get2b(&current_glyph.bounding_box[1], data + current_offset);
        current_offset += static_cast<uint32>(sizeof(int16));
        g_get2b(&current_glyph.bounding_box[2], data + current_offset);
        current_offset += static_cast<uint32>(sizeof(int16));
        g_get2b(&current_glyph.bounding_box[3], data + current_offset);
        current_offset += static_cast<uint32>(sizeof(int16));

        current_glyph.glyph_center.x() =
            static_cast<float>(current_glyph.bounding_box[0] + current_glyph.bounding_box[2]) / 2.0f;
        current_glyph.glyph_center.y() =
            static_cast<float>(current_glyph.bounding_box[1] + current_glyph.bounding_box[3]) / 2.0f;

        if (current_glyph.num_contours > 0)
        {
          // Simple glyph
          const auto nc = static_cast<uint16>(current_glyph.num_contours);
          FVector<uint16> contour_end(static_cast<size_t>(nc));
          current_glyph.path_list.resize(static_cast<size_t>(nc));

          for (uint16 j = 0; j < nc; ++j)
          {
            g_get2b(&contour_end[j], data + current_offset);
            current_offset += static_cast<uint32>(sizeof(uint16));
          }

          for (uint16 j = 0; j < nc; ++j)
          {
            const uint16 prev_end = (j > 0)
                ? contour_end[static_cast<size_t>(j) - 1]
                : static_cast<uint16>(0xFFFF); // wraps so that contour_end[j] - 0xFFFF == contour_end[j] + 1
            const uint16 num_pts = static_cast<uint16>(contour_end[j] - prev_end);
            if (point_index[j].size() < static_cast<size_t>(num_pts))
              point_index[j].resize(static_cast<size_t>(num_pts));
            points_per_contour[j] = num_pts;
          }

          // Skip instructions
          uint16 num_instructions = 0;
          g_get2b(&num_instructions, data + current_offset);
          current_offset += static_cast<uint32>(sizeof(uint16));
          current_offset += static_cast<uint32>(sizeof(uint8)) * num_instructions;

          const uint16 num_points = static_cast<uint16>(contour_end[static_cast<size_t>(nc) - 1] + 1);
          FVector<uint8> flags(static_cast<size_t>(num_points));
          FVector<Flags> flagsEnum(static_cast<size_t>(num_points));
          FVector<uint16> contour_index(static_cast<size_t>(num_points));
          uint16 current_contour_index     = 0;
          uint8 repeat_count               = 0;
          uint16 contour_count_first_point = 0;

          for (uint16 j = 0; j < num_points; ++j, ++contour_count_first_point)
          {
            if (repeat_count == 0)
            {
              get1b(&flags[j], data + current_offset);
              current_offset += static_cast<uint32>(sizeof(uint8));
              if (flags[j] & 0x8u)
              {
                get1b(&repeat_count, data + current_offset);
                current_offset += static_cast<uint32>(sizeof(uint8));
              }
            }
            else
            {
              flags[j] = flags[static_cast<size_t>(j) - 1];
              --repeat_count;
            }

            flagsEnum[j].offCurve = (flags[j] & 0x01u) == 0;
            flagsEnum[j].xShort   = (flags[j] & 0x02u) != 0;
            flagsEnum[j].yShort   = (flags[j] & 0x04u) != 0;
            flagsEnum[j].repeat   = (flags[j] & 0x08u) != 0;
            flagsEnum[j].xDual    = (flags[j] & 0x10u) != 0;
            flagsEnum[j].yDual    = (flags[j] & 0x20u) != 0;

            if (j > contour_end[current_contour_index])
            {
              ++current_contour_index;
              contour_count_first_point = 0;
            }
            contour_index[j]                                                    = current_contour_index;
            point_index[current_contour_index][contour_count_first_point] = j;
          }

          FVector<int16_v2> points(static_cast<size_t>(num_points));

          // Parse X coordinates
          for (uint16 j = 0; j < num_points; ++j)
          {
            if (flagsEnum[j].xDual && !flagsEnum[j].xShort)
            {
              points[j].x = (j > 0) ? points[static_cast<size_t>(j) - 1].x : 0;
            }
            else
            {
              if (flagsEnum[j].xShort)
              {
                get1b(&points[j].x, data + current_offset);
                current_offset += 1;
              }
              else
              {
                g_get2b(&points[j].x, data + current_offset);
                current_offset += 2;
              }
              if (flagsEnum[j].xShort && !flagsEnum[j].xDual)
                points[j].x = static_cast<int16>(-points[j].x);
              if (j > 0)
                points[j].x = static_cast<int16>(points[j].x + points[static_cast<size_t>(j) - 1].x);
            }
          }

          // Parse Y coordinates
          for (uint16 j = 0; j < num_points; ++j)
          {
            if (flagsEnum[j].yDual && !flagsEnum[j].yShort)
            {
              points[j].y = (j > 0) ? points[static_cast<size_t>(j) - 1].y : 0;
            }
            else
            {
              if (flagsEnum[j].yShort)
              {
                get1b(&points[j].y, data + current_offset);
                current_offset += 1;
              }
              else
              {
                g_get2b(&points[j].y, data + current_offset);
                current_offset += 2;
              }
              if (flagsEnum[j].yShort && !flagsEnum[j].yDual)
                points[j].y = static_cast<int16>(-points[j].y);
              if (j > 0)
                points[j].y = static_cast<int16>(points[j].y + points[static_cast<size_t>(j) - 1].y);
            }
          }

          // Generate contours
          for (uint16 j = 0; j < nc; ++j)
          {
            const uint16 npc = points_per_contour[j];
            Vec2 current_pen;

            const uint16 start_idx  = point_index[j][0];
            const Flags& start_flags = flagsEnum[start_idx];

            if (start_flags.offCurve)
            {
              const uint16 end_idx     = point_index[j][static_cast<size_t>(npc) - 1];
              const Flags& end_flags   = flagsEnum[end_idx];
              const int16_v2& p_start  = points[start_idx];
              const int16_v2& p_end    = points[end_idx];

              if (end_flags.offCurve)
              {
                current_pen.x() = static_cast<float>(p_start.x + p_end.x) / 2.0f;
                current_pen.y() = static_cast<float>(p_start.y + p_end.y) / 2.0f;
              }
              else
              {
                current_pen.x() = static_cast<float>(p_end.x);
                current_pen.y() = static_cast<float>(p_end.y);
              }
            }
            else
            {
              current_pen.x() = static_cast<float>(points[start_idx].x);
              current_pen.y() = static_cast<float>(points[start_idx].y);
            }

            for (uint16 k = 0; k < npc; ++k)
            {
              const uint16 curr_idx = point_index[j][static_cast<size_t>(k) % npc];
              const uint16 next_idx = point_index[j][(static_cast<size_t>(k) + 1) % npc];

              const int16_v2& p_curr = points[curr_idx];
              const int16_v2& p_next = points[next_idx];

              const Flags& f_curr = flagsEnum[curr_idx];
              const Flags& f_next = flagsEnum[next_idx];

              if (f_curr.offCurve)
              {
                Curve curve;
                curve.is_curve = true;
                curve.start    = current_pen;

                curve.control.x() = static_cast<float>(p_curr.x);
                curve.control.y() = static_cast<float>(p_curr.y);

                if (f_next.offCurve)
                {
                  curve.end.x() = static_cast<float>(p_curr.x + p_next.x) / 2.0f;
                  curve.end.y() = static_cast<float>(p_curr.y + p_next.y) / 2.0f;
                }
                else
                {
                  curve.end.x() = static_cast<float>(p_next.x);
                  curve.end.y() = static_cast<float>(p_next.y);
                }

                current_pen = curve.end;
                current_glyph.path_list[j].geometry.push_back(std::move(curve));
              }
              else
              {
                if (!f_next.offCurve)
                {
                  Curve curve;
                  curve.is_curve  = false;
                  curve.start.x() = static_cast<float>(p_curr.x);
                  curve.start.y() = static_cast<float>(p_curr.y);
                  curve.end.x()   = static_cast<float>(p_next.x);
                  curve.end.y()   = static_cast<float>(p_next.y);

                  curve.control.x() = (curve.start.x() + curve.end.x()) / 2.0f;
                  curve.control.y() = (curve.start.y() + curve.end.y()) / 2.0f;

                  current_pen = curve.end;
                  current_glyph.path_list[j].geometry.push_back(std::move(curve));
                }
                else
                {
                  current_pen.x() = static_cast<float>(p_curr.x);
                  current_pen.y() = static_cast<float>(p_curr.y);
                }
              }
            }
          }
        }
        else if (current_glyph.num_contours < 0)
        {
          // Composite glyph
          const int16 neg_contours = static_cast<int16>(-current_glyph.num_contours);

          for (int16 compound_glyph_index = 0; compound_glyph_index < neg_contours; ++compound_glyph_index)
          {
            uint16 glyf_flags = 0, glyphIndex = 0;
            do
            {
              g_get2b(&glyf_flags, data + current_offset);
              current_offset += static_cast<uint32>(sizeof(uint16));
              g_get2b(&glyphIndex, data + current_offset);
              current_offset += static_cast<uint32>(sizeof(uint16));

              int16 glyf_args1 = 0, glyf_args2 = 0;
              int8 glyf_args1_u8 = 0, glyf_args2_u8 = 0;
              bool is_word = false;

              if (glyf_flags & ARG_1_AND_2_ARE_WORDS)
              {
                g_get2b(&glyf_args1, data + current_offset);
                current_offset += static_cast<uint32>(sizeof(int16));
                g_get2b(&glyf_args2, data + current_offset);
                current_offset += static_cast<uint32>(sizeof(int16));
                is_word = true;
              }
              else
              {
                get1b(&glyf_args1_u8, data + current_offset);
                current_offset += static_cast<uint32>(sizeof(int8));
                get1b(&glyf_args2_u8, data + current_offset);
                current_offset += static_cast<uint32>(sizeof(int8));
              }

              // Matrix: [ ScaleX, Scale01, Scale10, ScaleY, TransX, TransY ]
              float xform[6] = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};

              if (glyf_flags & WE_HAVE_A_SCALE)
              {
                int16 xy_value = 0;
                g_get2b(&xy_value, data + current_offset);
                current_offset += static_cast<uint32>(sizeof(int16));
                xform[0] = to_2_14_float(xy_value);
                xform[3] = xform[0];
              }
              else if (glyf_flags & WE_HAVE_AN_X_AND_Y_SCALE)
              {
                int16 xy_values[2]{};
                g_get2b(&xy_values[0], data + current_offset);
                current_offset += static_cast<uint32>(sizeof(int16));
                g_get2b(&xy_values[1], data + current_offset);
                current_offset += static_cast<uint32>(sizeof(int16));
                xform[0] = to_2_14_float(xy_values[0]);
                xform[3] = to_2_14_float(xy_values[1]);
              }
              else if (glyf_flags & WE_HAVE_A_TWO_BY_TWO)
              {
                int16 xy_values[4]{};
                g_get2b(&xy_values[0], data + current_offset);
                current_offset += static_cast<uint32>(sizeof(int16));
                g_get2b(&xy_values[1], data + current_offset);
                current_offset += static_cast<uint32>(sizeof(int16));
                g_get2b(&xy_values[2], data + current_offset);
                current_offset += static_cast<uint32>(sizeof(int16));
                g_get2b(&xy_values[3], data + current_offset);
                current_offset += static_cast<uint32>(sizeof(int16));
                xform[0] = to_2_14_float(xy_values[0]);
                xform[1] = to_2_14_float(xy_values[1]);
                xform[2] = to_2_14_float(xy_values[2]);
                xform[3] = to_2_14_float(xy_values[3]);
              }

              bool matched_points = false;
              if (glyf_flags & ARGS_ARE_XY_VALUES)
              {
                xform[4] = static_cast<float>(is_word ? glyf_args1 : static_cast<int16>(glyf_args1_u8));
                xform[5] = static_cast<float>(is_word ? glyf_args2 : static_cast<int16>(glyf_args2_u8));

                if (glyf_flags & SCALED_COMPONENT_OFFSET)
                {
                  xform[4] *= xform[0];
                  xform[5] *= xform[3];
                }
              }
              else
              {
                matched_points = true;
              }

              if (glyf_flags & WE_HAVE_INSTRUCTIONS)
              {
                uint16 num_instr = 0;
                g_get2b(&num_instr, data + current_offset);
                current_offset += static_cast<uint32>(sizeof(uint16));
                current_offset += static_cast<uint32>(sizeof(uint8)) * num_instr;
              }

              if (!glyph_loaded[glyphIndex])
              {
                if (self(glyphIndex, self) < 0)
                {
                  logError("ttf-parser: bad glyph index in composite glyph: ", glyphIndex);
                  continue;
                }
              }

              const auto composite_it = parsed_glyphs.find(glyphIndex);
              if (composite_it == parsed_glyphs.end())
              {
                logError("ttf-parser: composite glyph references unseen glyph: ", glyphIndex);
                continue;
              }

              const Glyph& composite_glyph_element = composite_it->second;

              auto transform_curve = [&xform](const Curve& in) -> Curve
              {
                Curve out;
                const float* m = xform;

                out.start.x()   = in.start.x()   * m[0] + in.start.y()   * m[1] + m[4];
                out.start.y()   = in.start.x()   * m[2] + in.start.y()   * m[3] + m[5];
                out.control.x() = in.control.x() * m[0] + in.control.y() * m[1] + m[4];
                out.control.y() = in.control.x() * m[2] + in.control.y() * m[3] + m[5];
                out.end.x()     = in.end.x()     * m[0] + in.end.y()     * m[1] + m[4];
                out.end.y()     = in.end.x()     * m[2] + in.end.y()     * m[3] + m[5];
                out.is_curve    = in.is_curve;
                return out;
              };

              const uint32 path_count = static_cast<uint32>(composite_glyph_element.path_list.size());
              for (uint32 pi = 0; pi < path_count; ++pi)
              {
                const FVector<Curve>& src_curves = composite_glyph_element.path_list[pi].geometry;
                const uint32 curve_count = static_cast<uint32>(src_curves.size());
                Path new_path;

                if (!matched_points)
                {
                  for (uint32 ci = 0; ci < curve_count; ++ci)
                    new_path.geometry.emplace_back(transform_curve(src_curves[ci]));
                }
                else
                {
                  logError("ttf-parser: unsupported matched points in composite glyph");
                  continue;
                }
                current_glyph.path_list.emplace_back(std::move(new_path));
              }
            } while (glyf_flags & MORE_COMPONENTS);
          }
        }

        glyph_loaded[i] = true;
        return 0;
      };

      for (const auto& [codepoint, glyphId] : glyph_map)
      {
        parse_glyph(glyphId, parse_glyph);
        const auto glyph_it = parsed_glyphs.find(glyphId);
        if (glyph_it == parsed_glyphs.end())
          continue;
        Glyph glyph_copy  = glyph_it->second;
        glyph_copy.character = codepoint;
        font_data->glyphs.emplace(codepoint, std::move(glyph_copy));
      }

      // Kerning table
      font_data->has_kerning_table = (kern_offset != 0);
      if (kern_offset != 0)
      {
        uint32 current_offset = kern_offset;
        uint16 kern_table_version = 0, num_kern_subtables = 0;
        g_get2b(&kern_table_version, data + current_offset);
        current_offset += static_cast<uint32>(sizeof(uint16));
        g_get2b(&num_kern_subtables, data + current_offset);
        current_offset += static_cast<uint32>(sizeof(uint16));

        uint16 kern_length       = 0;
        uint32 kern_start_offset = current_offset;

        for (uint16 kern_subtable_index = 0; kern_subtable_index < num_kern_subtables; ++kern_subtable_index)
        {
          uint16 kern_version = 0, kern_coverage = 0;
          current_offset    = kern_start_offset + static_cast<uint32>(kern_length);
          kern_start_offset = current_offset;

          g_get2b(&kern_version, data + current_offset);
          current_offset += static_cast<uint32>(sizeof(uint16));
          g_get2b(&kern_length, data + current_offset);
          current_offset += static_cast<uint32>(sizeof(uint16));

          if (kern_version != 0)
          {
            current_offset += static_cast<uint32>(kern_length) - static_cast<uint32>(sizeof(uint16)) * 3;
            continue;
          }

          g_get2b(&kern_coverage, data + current_offset);
          current_offset += static_cast<uint32>(sizeof(uint16));

          uint16 num_kern_pairs = 0;
          g_get2b(&num_kern_pairs, data + current_offset);
          current_offset += static_cast<uint32>(sizeof(uint16));
          current_offset += static_cast<uint32>(sizeof(uint16)) * 3;

          for (uint16 kern_index = 0; kern_index < num_kern_pairs; ++kern_index)
          {
            uint16 kern_left = 0, kern_right = 0;
            int16 kern_value = 0;

            g_get2b(&kern_left, data + current_offset);
            current_offset += static_cast<uint32>(sizeof(uint16));
            g_get2b(&kern_right, data + current_offset);
            current_offset += static_cast<uint32>(sizeof(uint16));
            g_get2b(&kern_value, data + current_offset);
            current_offset += static_cast<uint32>(sizeof(int16));

            const auto leftIt  = glyph_reverse_map.find(kern_left);
            const auto rightIt = glyph_reverse_map.find(kern_right);
            if (leftIt == glyph_reverse_map.end() || rightIt == glyph_reverse_map.end())
              continue;

            const uint32 kern_left_char  = leftIt->second;
            const uint32 kern_right_char = rightIt->second;

            const uint64 kern_key =
                (static_cast<uint64>(kern_left_char) << 32) |
                 static_cast<uint64>(kern_right_char);

            font_data->kerning_table[kern_key] = kern_value;
          }
        }
      }

      font_data->meta_data.unitsPerEm = head_table.unitsPerEm;
      font_data->meta_data.ascender   = hhea_table.Ascender;
      font_data->meta_data.descender  = hhea_table.Descender;
      font_data->meta_data.lineGap    = hhea_table.LineGap;

      return 0;
    }

    int16 get_kerning_offset(TTFFontData* font_data, uint32 left_glyph, uint32 right_glyph)
    {
      if (!font_data->has_kerning_table)
        return 0;

      const uint64 key =
          (static_cast<uint64>(left_glyph) << 32) |
           static_cast<uint64>(right_glyph);

      const auto it = font_data->kerning_table.find(key);
      return (it == font_data->kerning_table.end()) ? static_cast<int16>(0) : it->second;
    }
  }
}
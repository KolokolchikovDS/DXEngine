module;
#include <stdint.h>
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

    thread_local TTF_FONT_MEM_CPY get2b;
    thread_local TTF_FONT_MEM_CPY get4b;
    thread_local TTF_FONT_MEM_CPY get8b;
    thread_local uint32 little_endian_test = 0x01234567;
    thread_local bool endian_tested        = false;

    struct Flags
    {
      bool xDual;
      bool yDual;
      bool xShort;
      bool yShort;
      bool repeat;
      bool offCurve;
    };

    enum COMPOUND_GLYPH_FLAGS
    {
      ARG_1_AND_2_ARE_WORDS = 0x0001,
      ARGS_ARE_XY_VALUES = 0x0002,
      ROUND_XY_TO_GRID = 0x0004,
      WE_HAVE_A_SCALE = 0x0008,
      MORE_COMPONENTS = 0x0020,
      WE_HAVE_AN_X_AND_Y_SCALE = 0x0040,
      WE_HAVE_A_TWO_BY_TWO = 0x0080,
      WE_HAVE_INSTRUCTIONS = 0x0100,
      USE_MY_METRICS = 0x0200,
      OVERLAP_COMPOUND = 0x0400,
      SCALED_COMPONENT_OFFSET = 0x0800,
      UNSCALED_COMPONENT_OFFSET = 0x1000
    };

    struct TTFHeader
    {
      uint32 version;
      uint16 numTables;
      uint16 searchRange;
      uint16 entrySelector;
      uint16 rangeShift;

      uint32 parse(const char* data, uint32 offset);
    };

    struct TableEntry
    {
      uint32 tag;
      char tagstr[5];
      uint32 checkSum;
      uint32 offsetPos;
      uint32 length;

      uint32 parse(const char* data, uint32 offset);
    };

    struct HeadTable
    {
      float tableVersion;
      float fontRevision;
      uint32 checkSumAdjustment;
      uint32 magicNumber; //0x5F0F3CF5
      uint16 flags;
      uint16 unitsPerEm;
      long long createdDate;
      long long modifiedData;
      short xMin;
      short yMin;
      short xMax;
      short yMax;
      uint16 macStyle;
      uint16 lowestRecPPEM;
      short fontDirectionHintl;
      short indexToLocFormat;
      short glyphDataFormat;

      uint32 parse(const char* data, uint32 offset);
    };

    struct MaximumProfile
    {
      float version;
      uint16 numGlyphs;
      uint16 maxPoints;
      uint16 maxContours;
      uint16 maxCompositePoints;
      uint16 maxCompositeContours;
      uint16 maxZones;
      uint16 maxTwilightPoints;
      uint16 maxStorage;
      uint16 maxFunctionDefs;
      uint16 maxInstructionDefs;
      uint16 maxStackElements;
      uint16 maxSizeOfInstructions;
      uint16 maxComponentElements;
      uint16 maxComponentDepth;

      uint32 parse(const char* data, uint32 offset);
    };

    struct NameValue
    {
      uint16 platformID;
      uint16 encodingID;
      uint16 languageID;
      uint16 nameID;
      uint16 length;
      uint16 offset_value;

      uint32 parse(const char* data, uint32 offset);
    };

    struct NameTable
    {
      uint16 format;
      uint16 count;
      uint16 stringOffset;
      FVector<NameValue> nameRecord;

      uint32 parse(
          const char* data,
          uint32 offset,
          FHashMap<uint64_t, FVector<FString>>& names,
          uint16 max_number_of_names = 25);
    };

    struct HHEATable
    {
      uint16 majorVersion;
      uint16 minorVersion;
      int16 Ascender;
      int16 Descender;
      int16 LineGap;
      uint16 advanceWidthMax;
      int16 minLeftSideBearing;
      int16 minRightSideBearing;
      int16 xMaxExtent;
      int16 caretSlopeRise;
      int16 caretSlopeRun;
      int16 caretOffset;
      int16 metricDataFormat;
      uint16 numberOfHMetrics;

      uint32 parse(const char* data, uint32 offset);
    };

    //Copying functions for big and little endian
    void get4b_be(void* dst, const char* src)
    {
      ((uint8*)dst)[0] = src[0];
      ((uint8*)dst)[1] = src[1];
      ((uint8*)dst)[2] = src[2];
      ((uint8*)dst)[3] = src[3];
    }

    void get4b_le(void* dst, const char* src)
    {
      ((uint8*)dst)[0] = src[3];
      ((uint8*)dst)[1] = src[2];
      ((uint8*)dst)[2] = src[1];
      ((uint8*)dst)[3] = src[0];
    }

    void get8b_be(void* dst, const char* src)
    {
      ((uint8*)dst)[0] = src[0];
      ((uint8*)dst)[1] = src[1];
      ((uint8*)dst)[2] = src[2];
      ((uint8*)dst)[3] = src[3];
      ((uint8*)dst)[4] = src[4];
      ((uint8*)dst)[5] = src[5];
      ((uint8*)dst)[6] = src[6];
      ((uint8*)dst)[7] = src[7];
    }

    void get8b_le(void* dst, const char* src)
    {
      ((uint8*)dst)[0] = src[7];
      ((uint8*)dst)[1] = src[6];
      ((uint8*)dst)[2] = src[5];
      ((uint8*)dst)[3] = src[4];
      ((uint8*)dst)[4] = src[3];
      ((uint8*)dst)[5] = src[2];
      ((uint8*)dst)[6] = src[1];
      ((uint8*)dst)[7] = src[0];
    }

    void get2b_be(void* dst, const char* src)
    {
      ((uint8*)dst)[0] = src[0];
      ((uint8*)dst)[1] = src[1];
    }

    void get2b_le(void* dst, const char* src)
    {
      ((uint8*)dst)[0] = src[1];
      ((uint8*)dst)[1] = src[0];
    }

    void get1b(void* dst, const char* src)
    {
      ((uint8*)dst)[0] = src[0];
    }

    float to_2_14_float(int16 value)
    {
      return (float(value & 0x3fff) / float(1 << 14)) + (-2 * ((value >> 15) & 0x1) + ((value >> 14) & 0x1));
    }

    uint32 TTFHeader::parse(const char* data, uint32 offset)
    {
      get4b(&version, data + offset);
      offset += sizeof(uint32);
      get2b(&numTables, data + offset);
      offset += sizeof(uint16);
      /*get2b(&searchRange, data + offset); offset += sizeof(uint16);
      get2b(&entrySelector, data + offset); offset += sizeof(uint16);
      get2b(&rangeShift, data + offset); offset += sizeof(uint16);*/
      offset += sizeof(uint16) * 3;
      return offset;
    }

    uint32 TableEntry::parse(const char* data, uint32 offset)
    {
      get4b(&tag, data + offset);
      memcpy(tagstr, data + offset, sizeof(uint32));
      tagstr[4] = 0;
      offset += sizeof(uint32);
      get4b(&checkSum, data + offset);
      offset += sizeof(uint32);
      get4b(&offsetPos, data + offset);
      offset += sizeof(uint32);
      get4b(&length, data + offset);
      offset += sizeof(uint32);
      return offset;
    }

    uint32 HeadTable::parse(const char* data, uint32 offset)
    {
      get4b(&tableVersion, data + offset);
      offset += sizeof(uint32);
      get4b(&fontRevision, data + offset);
      offset += sizeof(uint32);
      get4b(&checkSumAdjustment, data + offset);
      offset += sizeof(uint32);
      get4b(&magicNumber, data + offset);
      offset += sizeof(uint32);
      get2b(&flags, data + offset);
      offset += sizeof(uint16);
      get2b(&unitsPerEm, data + offset);
      offset += sizeof(uint16);
      get8b(&createdDate, data + offset);
      offset += sizeof(uint64_t);
      get8b(&modifiedData, data + offset);
      offset += sizeof(uint64_t);
      get2b(&xMin, data + offset);
      offset += sizeof(short);
      get2b(&yMin, data + offset);
      offset += sizeof(short);
      get2b(&xMax, data + offset);
      offset += sizeof(short);
      get2b(&yMax, data + offset);
      offset += sizeof(short);
      get2b(&macStyle, data + offset);
      offset += sizeof(uint16);
      get2b(&lowestRecPPEM, data + offset);
      offset += sizeof(uint16);
      get2b(&fontDirectionHintl, data + offset);
      offset += sizeof(short);
      get2b(&indexToLocFormat, data + offset);
      offset += sizeof(short);
      get2b(&glyphDataFormat, data + offset);
      offset += sizeof(short);
      return offset;
    }

    uint32 MaximumProfile::parse(const char* data, uint32 offset)
    {
      get4b(&version, data + offset);
      offset += sizeof(uint32);
      get2b(&numGlyphs, data + offset);
      offset += sizeof(uint16);
      get2b(&maxPoints, data + offset);
      offset += sizeof(uint16);
      get2b(&maxContours, data + offset);
      offset += sizeof(uint16);
      get2b(&maxCompositePoints, data + offset);
      offset += sizeof(uint16);
      get2b(&maxCompositeContours, data + offset);
      offset += sizeof(uint16);
      get2b(&maxZones, data + offset);
      offset += sizeof(uint16);
      get2b(&maxTwilightPoints, data + offset);
      offset += sizeof(uint16);
      get2b(&maxStorage, data + offset);
      offset += sizeof(uint16);
      get2b(&maxFunctionDefs, data + offset);
      offset += sizeof(uint16);
      get2b(&maxInstructionDefs, data + offset);
      offset += sizeof(uint16);
      get2b(&maxStackElements, data + offset);
      offset += sizeof(uint16);
      get2b(&maxSizeOfInstructions, data + offset);
      offset += sizeof(uint16);
      get2b(&maxComponentElements, data + offset);
      offset += sizeof(uint16);
      get2b(&maxComponentDepth, data + offset);
      offset += sizeof(uint16);
      return offset;
    }

    uint32 NameValue::parse(const char* data, uint32 offset)
    {
      get2b(&platformID, data + offset);
      offset += sizeof(uint16);
      get2b(&encodingID, data + offset);
      offset += sizeof(uint16);
      get2b(&languageID, data + offset);
      offset += sizeof(uint16);
      get2b(&nameID, data + offset);
      offset += sizeof(uint16);
      get2b(&length, data + offset);
      offset += sizeof(uint16);
      get2b(&offset_value, data + offset);
      offset += sizeof(uint16);
      return offset;
    }

    uint32 NameTable::parse(
        const char* data,
        uint32 offset,
        FHashMap<uint64_t, FVector<FString>>& names,
        uint16 max_number_of_names)
    {
      uint32 offset_start = offset;

      get2b(&format, data + offset);
      offset += sizeof(uint16);
      get2b(&count, data + offset);
      offset += sizeof(uint16);
      get2b(&stringOffset, data + offset);
      offset += sizeof(uint16);

      nameRecord.resize(count);
      for (auto i = 0; i < count; i++)
      {
        offset = nameRecord[i].parse(data, offset);

        if (nameRecord[i].nameID >= max_number_of_names)
          continue;

        std::vector<char> temp_buffer(nameRecord[i].length);

        memcpy(temp_buffer.data(), data + offset_start + stringOffset + nameRecord[i].offset_value, nameRecord[i].length);

        uint16 string_length = nameRecord[i].length;

        bool is_wide = (string_length > 0 && temp_buffer[0] == 0);

        if (is_wide)
        {
          string_length = string_length >> 1;
          for (auto j = 0; j < string_length; j++)
          {
            temp_buffer[j] = temp_buffer[j * 2 + 1];
          }
        }

        const auto current_name_record_index = uint64_t(nameRecord[i].platformID) << 32 | (uint64_t(nameRecord[i].encodingID) << 16) | (
                                                 uint64_t(nameRecord[i].languageID));

        auto& current_name_record_vec = names[current_name_record_index];

        if (current_name_record_vec.size() <= nameRecord[i].nameID)
        {
          uint32 new_size = (nameRecord[i].nameID + 1 > max_number_of_names) ? nameRecord[i].nameID + 1 : max_number_of_names;
          if (new_size <= nameRecord[i].nameID)
            new_size = nameRecord[i].nameID + 1;

          current_name_record_vec.resize(new_size);
        }

        current_name_record_vec[nameRecord[i].nameID].assign(temp_buffer.data(), string_length);
      }
      return offset;
    }

    uint32 HHEATable::parse(const char* data, uint32 offset)
    {
      get2b(&majorVersion, data + offset);
      offset += sizeof(uint16);
      get2b(&minorVersion, data + offset);
      offset += sizeof(uint16);
      get2b(&Ascender, data + offset);
      offset += sizeof(int16);
      get2b(&Descender, data + offset);
      offset += sizeof(int16);
      get2b(&LineGap, data + offset);
      offset += sizeof(int16);
      get2b(&advanceWidthMax, data + offset);
      offset += sizeof(uint16);
      get2b(&minLeftSideBearing, data + offset);
      offset += sizeof(int16);
      get2b(&minRightSideBearing, data + offset);
      offset += sizeof(int16);
      get2b(&xMaxExtent, data + offset);
      offset += sizeof(int16);
      get2b(&caretSlopeRise, data + offset);
      offset += sizeof(int16);
      get2b(&caretSlopeRun, data + offset);
      offset += sizeof(int16);
      get2b(&caretOffset, data + offset);
      offset += sizeof(int16);
      offset += sizeof(int16) * 4;
      get2b(&metricDataFormat, data + offset);
      offset += sizeof(int16);
      get2b(&numberOfHMetrics, data + offset);
      offset += sizeof(uint16);
      return offset;
    }

    uint64_t TTFFontData::FontNameData::to_uint64() const
    {
      return (uint64_t(platformID) << 32) | (uint64_t(encodingID) << 16) | uint64_t(languageID);
    }

    void TTFFontData::FontNameData::from_uint64(uint64_t _value)
    {
      platformID = uint16((_value >> 32) & 0xFFFF);
      encodingID = uint16((_value >> 16) & 0xFFFF);
      languageID = uint16(_value & 0xFFFF);
    }


    int8 parse_file(const char* file_name, TTFFontData* font_data)
    {
      FString data_str;
      std::ifstream file(file_name, std::ifstream::binary);
      if (!file)
      {
        logError("File ", file_name, " not exist.");
        return -1;
      }

      file.seekg(0, std::ios::end);
      data_str.reserve(file.tellg());
      file.seekg(0, std::ios::beg);
      data_str.assign((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
      file.close();


      int error = parse_data(data_str.data(), font_data);
      return error;
    }

    /*
    * Parse a ttf font and output glyph data into FontData
    */
    int8 parse_data(const char* data, TTFFontData* font_data)
    {
      if (endian_tested == false)
      {
        if (((*((uint8*)(&little_endian_test))) == 0x67) == true)
        {
          get2b = get2b_le;
          get4b = get4b_le;
          get8b = get8b_le;
        }
        else
        {
          get2b = get2b_be;
          get4b = get4b_be;
          get8b = get8b_be;
        }
        endian_tested = true;
      }

      uint32 ptr = 0;
      TTFHeader header;
      ptr = header.parse(data, ptr);
      FHashMap<FString, TableEntry> table_map;
      for (uint16 i = 0; i < header.numTables; i++)
      {
        TableEntry te;
        ptr                  = te.parse(data, ptr);
        table_map[te.tagstr] = te;
      }
      auto head_table_entry = table_map.find("head");
      if (head_table_entry == table_map.end())
        return -2;
      HeadTable head_table;
      ptr                   = head_table.parse(data, head_table_entry->second.offsetPos);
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

      //iterate through all name table platform, encoding and language combinations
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
      FVector<uint32> glyph_index(max_profile.numGlyphs);
      uint32 end_of_glyf = 0;
      if (head_table.indexToLocFormat == 0)
      {
        uint32 byte_offset = loca_table_entry->second.offsetPos;
        for (uint16 i = 0; i < max_profile.numGlyphs; i++, byte_offset += sizeof(uint16))
        {
          get2b(&glyph_index[i], data + byte_offset);
          glyph_index[i] = glyph_index[i] << 1;
        }
        get2b(&end_of_glyf, data + byte_offset);
        end_of_glyf = end_of_glyf << 1;
      }
      else
      {
        uint32 byte_offset = loca_table_entry->second.offsetPos;
        for (uint16 i = 0; i < max_profile.numGlyphs; i++, byte_offset += sizeof(uint32))
        {
          get4b(&glyph_index[i], data + byte_offset);
        }
        get4b(&end_of_glyf, data + byte_offset);
      }

      auto cmap_table_entry = table_map.find("cmap");
      if (cmap_table_entry == table_map.end())
        return -2;
      uint32 cmap_offset = cmap_table_entry->second.offsetPos + sizeof(uint16); //Skip version
      uint16 cmap_num_tables;
      get2b(&cmap_num_tables, data + cmap_offset);
      cmap_offset += sizeof(uint16);

      std::map<uint32, uint16> glyph_map;
      std::map<uint16, uint32> glyph_reverse_map;

      bool valid_cmap_table = false;
      for (uint16 i = 0; i < cmap_num_tables; i++)
      {
        uint16 platformID, encodingID;
        uint32 cmap_subtable_offset;
        get2b(&platformID, data + cmap_offset);
        cmap_offset += sizeof(uint16);
        get2b(&encodingID, data + cmap_offset);
        cmap_offset += sizeof(uint16);
        get4b(&cmap_subtable_offset, data + cmap_offset);
        cmap_offset += sizeof(uint32);

        if (!((platformID == 0 && encodingID == 3) || (platformID == 3 && encodingID == 1))) //unsupported encoding
          continue;

        cmap_subtable_offset += cmap_table_entry->second.offsetPos;
        uint16 format, length;
        get2b(&format, data + cmap_subtable_offset);
        cmap_subtable_offset += sizeof(uint16);
        get2b(&length, data + cmap_subtable_offset);
        cmap_subtable_offset += sizeof(uint16);

        if (format != 4)
          continue;

        uint16 language, segCountX2; // , searchRange, entrySelector, rangeShift;
        get2b(&language, data + cmap_subtable_offset);
        cmap_subtable_offset += sizeof(uint16);
        get2b(&segCountX2, data + cmap_subtable_offset);
        cmap_subtable_offset += sizeof(uint16);
        //get2b(&searchRange, data + cmap_subtable_offset); cmap_subtable_offset += sizeof(uint16);
        //get2b(&entrySelector, data + cmap_subtable_offset); cmap_subtable_offset += sizeof(uint16);
        //get2b(&rangeShift, data + cmap_subtable_offset); cmap_subtable_offset += sizeof(uint16);
        cmap_subtable_offset += sizeof(uint16) * 3;

        uint16 segCount = segCountX2 >> 1;
        FVector<uint16> endCount(segCount), startCount(segCount), idRangeOffset(segCount);
        FVector<int16> idDelta(segCount);
        for (uint16 j = 0; j < segCount; j++)
        {
          get2b(&endCount[j], data + cmap_subtable_offset);
          cmap_subtable_offset += sizeof(uint16);
        }
        cmap_subtable_offset += sizeof(uint16);
        for (uint16 j = 0; j < segCount; j++)
        {
          get2b(&startCount[j], data + cmap_subtable_offset);
          get2b(&idDelta[j], data + cmap_subtable_offset + sizeof(uint16) * segCount);
          get2b(&idRangeOffset[j], data + cmap_subtable_offset + sizeof(uint16) * segCount * 2);
          if (idRangeOffset[j] == 0)
          {
            for (uint32 k = startCount[j]; k <= endCount[j]; k++)
            {
              glyph_map[k]                      = k + idDelta[j];
              glyph_reverse_map[k + idDelta[j]] = k;
            }
          }
          else
          {
            uint32 glyph_address_offset = cmap_subtable_offset + sizeof(uint16) * segCount * 2; //idRangeOffset_ptr
            for (uint32 k = startCount[j]; k <= endCount[j]; k++)
            {
              uint32 glyph_address_index_offset = idRangeOffset[j] + 2 * (k - startCount[j]) + glyph_address_offset;
              uint16& glyph_map_value           = glyph_map[k];
              get2b(&glyph_map_value, data + glyph_address_index_offset);
              glyph_map_value += idDelta[j];
              glyph_reverse_map[glyph_map_value] = k;
            }
          }
          cmap_subtable_offset += sizeof(uint16);
        }
        valid_cmap_table = true;
        break;
      }
      if (!valid_cmap_table)
        logError("ttf-parser: No valid cmap table found");

      HHEATable hhea_table;
      auto hhea_table_entry = table_map.find("hhea");
      if (hhea_table_entry == table_map.end())
        return -2;
      uint32 hhea_offset = hhea_table.parse(data, hhea_table_entry->second.offsetPos);

      auto glyf_table_entry = table_map.find("glyf");
      if (glyf_table_entry == table_map.end())
        return -2;
      uint32 glyf_offset = glyf_table_entry->second.offsetPos;

      auto kern_table_entry = table_map.find("kern");
      uint32 kern_offset    = 0;
      if (kern_table_entry != table_map.end())
        kern_offset = kern_table_entry->second.offsetPos;

      auto hmtx_table_entry = table_map.find("hmtx");
      if (hmtx_table_entry == table_map.end())
        return -2;
      uint32 hmtx_offset              = hmtx_table_entry->second.offsetPos;
      uint16 last_glyph_advance_width = 0;

      FVector<FVector<uint16>> point_index((max_profile.maxContours < 4096) ? max_profile.maxContours : 4096);
      FVector<uint16> points_per_contour((max_profile.maxContours < 4096) ? max_profile.maxContours : 4096);

      if (!max_profile.numGlyphs)
        return -1;

      bool* glyph_loaded = new bool[max_profile.numGlyphs];
      memset(glyph_loaded, 0, sizeof(bool) * max_profile.numGlyphs);

      auto parse_glyph = [&](uint16 i, auto&& self) -> int8_t
      {
        if (glyph_loaded[i] == true)
          return 1;

        const auto glyph_character_index = glyph_reverse_map[i];

        Glyph& current_glyph      = font_data->glyphs[glyph_character_index];
        current_glyph.glyph_index = i;
        current_glyph.character   = glyph_character_index;

        if (i < hhea_table.numberOfHMetrics)
        {
          get2b(&current_glyph.advance_width, data + hmtx_offset + i * sizeof(uint32));
          last_glyph_advance_width = current_glyph.advance_width;
          get2b(&current_glyph.left_side_bearing, data + hmtx_offset + i * sizeof(uint32) + sizeof(uint16));
        }
        else
          current_glyph.advance_width = last_glyph_advance_width;

        if (i != max_profile.numGlyphs - 1 && glyph_index[i] == glyph_index[i + 1])
        {
          glyph_loaded[i] = true;
          return -1;
        }
        if (glyph_index[i] >= end_of_glyf)
          return -1;

        uint32 current_offset = glyf_offset + glyph_index[i];

        get2b(&current_glyph.num_contours, data + current_offset);
        current_offset += sizeof(int16);
        get2b(&current_glyph.bounding_box[0], data + current_offset);
        current_offset += sizeof(int16);
        get2b(&current_glyph.bounding_box[1], data + current_offset);
        current_offset += sizeof(int16);
        get2b(&current_glyph.bounding_box[2], data + current_offset);
        current_offset += sizeof(int16);
        get2b(&current_glyph.bounding_box[3], data + current_offset);
        current_offset += sizeof(int16);

        current_glyph.glyph_center.x() = (current_glyph.bounding_box[0] + current_glyph.bounding_box[2]) / 2.0f;
        current_glyph.glyph_center.y() = (current_glyph.bounding_box[1] + current_glyph.bounding_box[3]) / 2.0f;

        if (current_glyph.num_contours > 0)
        {
          //Simple glyph
          FVector<uint16> contour_end(current_glyph.num_contours);
          current_glyph.path_list.resize(current_glyph.num_contours);
          for (uint16 j = 0; j < current_glyph.num_contours; j++)
          {
            get2b(&contour_end[j], data + current_offset);
            current_offset += sizeof(uint16);
          }
          for (uint16 j = 0; j < current_glyph.num_contours; j++)
          {
            uint16 num_points = contour_end[j] - (j ? contour_end[j - 1] : -1);
            if (point_index[j].size() < num_points)
              point_index[j].resize(num_points);
            points_per_contour[j] = num_points;
          }

          //Skip instructions
          uint16 num_instructions;
          get2b(&num_instructions, data + current_offset);
          current_offset += sizeof(uint16);
          current_offset += sizeof(uint8) * num_instructions;

          uint16 num_points = contour_end[current_glyph.num_contours - 1] + 1;
          FVector<uint8> flags(num_points);
          FVector<Flags> flagsEnum(num_points);
          FVector<uint16> contour_index(num_points);
          uint16 current_contour_index     = 0;
          int16 repeat                     = 0;
          uint16 coutour_count_first_point = 0;
          for (uint16 j = 0; j < num_points; j++, coutour_count_first_point++)
          {
            if (repeat == 0)
            {
              get1b(&flags[j], data + current_offset);
              current_offset += sizeof(uint8);
              if (flags[j] & 0x8)
              {
                get1b(&repeat, data + current_offset);
                current_offset += sizeof(uint8);
              }
            }
            else
            {
              flags[j] = flags[j - 1];
              repeat--;
            }
            flagsEnum[j].offCurve = (!(flags[j] & 0b00000001)) != 0;
            flagsEnum[j].xShort   = (flags[j] & 0b00000010) != 0;
            flagsEnum[j].yShort   = (flags[j] & 0b00000100) != 0;
            flagsEnum[j].repeat   = (flags[j] & 0b00001000) != 0;
            flagsEnum[j].xDual    = (flags[j] & 0b00010000) != 0;
            flagsEnum[j].yDual    = (flags[j] & 0b00100000) != 0;
            if (j > contour_end[current_contour_index])
            {
              current_contour_index++;
              coutour_count_first_point = 0;
            }
            contour_index[j]                                              = current_contour_index;
            point_index[current_contour_index][coutour_count_first_point] = j;
          }
          uint16 current_flag_size = 1;
          FVector<int16_v2> points;
          points.resize(num_points);
          for (uint16 j = 0; j < num_points; j++)
          {
            if (flagsEnum[j].xDual && !flagsEnum[j].xShort)
              points[j].x = j ? points[j - 1].x : 0;
            else
            {
              if (flagsEnum[j].xShort)
              {
                get1b(&points[j].x, data + current_offset);
                current_offset += 1;
              }
              else
              {
                get2b(&points[j].x, data + current_offset);
                current_offset += 2;
              }
              if (flagsEnum[j].xShort && !flagsEnum[j].xDual)
                points[j].x *= -1;
              if (j != 0)
                points[j].x += points[j - 1].x;
            }
          }
          for (uint16 j = 0; j < num_points; j++)
          {
            if (flagsEnum[j].yDual && !flagsEnum[j].yShort)
              points[j].y = j ? points[j - 1].y : 0;
            else
            {
              if (flagsEnum[j].yShort)
              {
                get1b(&points[j].y, data + current_offset);
                current_offset += 1;
              }
              else
              {
                get2b(&points[j].y, data + current_offset);
                current_offset += 2;
              }
              if (flagsEnum[j].yShort && !flagsEnum[j].yDual)
                points[j].y *= -1;
              if (j != 0)
                points[j].y += points[j - 1].y;
            }
          }

          //Generate contours
          for (uint16 j = 0; j < current_glyph.num_contours; j++)
          {
            const uint16& num_points_per_contour = points_per_contour[j];
            Vec2 current_pen;

            // 1. Determine Start
            const uint16& start_idx  = point_index[j][0];
            const Flags& start_flags = flagsEnum[start_idx];

            if (start_flags.offCurve)
            {
              const uint16& end_idx   = point_index[j][num_points_per_contour - 1];
              const Flags& end_flags  = flagsEnum[end_idx];
              const int16_v2& p_start = points[start_idx];
              const int16_v2& p_end   = points[end_idx];

              if (end_flags.offCurve)
              {
                current_pen.x() = (p_start.x + p_end.x) / 2.0f;
                current_pen.y() = (p_start.y + p_end.y) / 2.0f;
              }
              else
              {
                current_pen.x() = p_end.x;
                current_pen.y() = p_end.y;
              }
            }
            else
            {
              current_pen.x() = points[start_idx].x;
              current_pen.y() = points[start_idx].y;
            }

            // 2. Iterate
            for (uint16 k = 0; k < num_points_per_contour; k++)
            {
              const uint16& curr_idx = point_index[j][k % num_points_per_contour];
              const uint16& next_idx = point_index[j][(k + 1) % num_points_per_contour];

              const int16_v2& p_curr = points[curr_idx];
              const int16_v2& p_next = points[next_idx];

              const Flags& f_curr = flagsEnum[curr_idx];
              const Flags& f_next = flagsEnum[next_idx];

              if (f_curr.offCurve)
              {
                Curve curve;
                curve.is_curve = true;
                curve.start    = current_pen;

                curve.control.x() = p_curr.x;
                curve.control.y() = p_curr.y;

                if (f_next.offCurve)
                {
                  curve.end.x() = (p_curr.x + p_next.x) / 2.0f;
                  curve.end.y() = (p_curr.y + p_next.y) / 2.0f;
                }
                else
                {
                  curve.end.x() = p_next.x;
                  curve.end.y() = p_next.y;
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
                  curve.start.x() = p_curr.x;
                  curve.start.y() = p_curr.y;

                  curve.end.x() = p_next.x;
                  curve.end.y() = p_next.y;

                  curve.control.x() = (curve.start.x() + curve.end.x()) / 2.0f;
                  curve.control.y() = (curve.start.y() + curve.end.y()) / 2.0f;
                  
                  current_pen = curve.end;

                  current_glyph.path_list[j].geometry.push_back(std::move(curve));
                }
                else
                {
                  current_pen.x() = p_curr.x;
                  current_pen.y() = p_curr.y;
                }
              }
            }
          }
        }

        else
        {
          // --- COMPOSITE GLYPH PROCESSING ---
          // A composite glyph is made of references to other glyphs (components)
          for (auto compound_glyph_index = 0; compound_glyph_index < -current_glyph.num_contours; compound_glyph_index++)
          {
            uint16 glyf_flags, glyphIndex;
            do
            {
              get2b(&glyf_flags, data + current_offset);
              current_offset += sizeof(uint16);
              get2b(&glyphIndex, data + current_offset);
              current_offset += sizeof(uint16);

              // 1. Parse Arguments (Offset or Point Matching)
              int16 glyf_args1, glyf_args2;
              int8_t glyf_args1_u8, glyf_args2_u8;
              bool is_word = false;
              if (glyf_flags & ARG_1_AND_2_ARE_WORDS)
              {
                get2b(&glyf_args1, data + current_offset);
                current_offset += sizeof(int16);
                get2b(&glyf_args2, data + current_offset);
                current_offset += sizeof(int16);
                is_word = true;
              }
              else
              {
                get1b(&glyf_args1_u8, data + current_offset);
                current_offset += sizeof(int8_t);
                get1b(&glyf_args2_u8, data + current_offset);
                current_offset += sizeof(int8_t);
              }

              // 2. Parse Transformation Matrix (Scale, Rotation)
              // Matrix structure: [ ScaleX, Scale01, Scale10, ScaleY, TransX, TransY ]
              float composite_glyph_element_transformation[6] = {1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f};

              if (glyf_flags & WE_HAVE_A_SCALE)
              {
                int16 xy_value;
                get2b(&xy_value, data + current_offset);
                current_offset += sizeof(int16);
                composite_glyph_element_transformation[0] = to_2_14_float(xy_value); // Scale X
                composite_glyph_element_transformation[3] = to_2_14_float(xy_value); // Scale Y
              }
              else if (glyf_flags & WE_HAVE_AN_X_AND_Y_SCALE)
              {
                int16 xy_values[2];
                get2b(&xy_values[0], data + current_offset);
                current_offset += sizeof(int16);
                get2b(&xy_values[1], data + current_offset);
                current_offset += sizeof(int16);
                composite_glyph_element_transformation[0] = to_2_14_float(xy_values[0]);
                composite_glyph_element_transformation[3] = to_2_14_float(xy_values[1]);
              }
              else if (glyf_flags & WE_HAVE_A_TWO_BY_TWO)
              {
                int16 xy_values[4];
                get2b(&xy_values[0], data + current_offset);
                current_offset += sizeof(int16);
                get2b(&xy_values[1], data + current_offset);
                current_offset += sizeof(int16);
                get2b(&xy_values[2], data + current_offset);
                current_offset += sizeof(int16);
                get2b(&xy_values[3], data + current_offset);
                current_offset += sizeof(int16);
                composite_glyph_element_transformation[0] = to_2_14_float(xy_values[0]);
                composite_glyph_element_transformation[1] = to_2_14_float(xy_values[1]);
                composite_glyph_element_transformation[2] = to_2_14_float(xy_values[2]);
                composite_glyph_element_transformation[3] = to_2_14_float(xy_values[3]);
              }

              // 3. Calculate Translation (Offset)
              bool matched_points = false;
              if (glyf_flags & ARGS_ARE_XY_VALUES)
              {
                composite_glyph_element_transformation[4] = float(is_word ? glyf_args1 : glyf_args1_u8);
                composite_glyph_element_transformation[5] = float(is_word ? glyf_args2 : glyf_args2_u8);

                // If SCALED_COMPONENT_OFFSET is set, scale the translation values
                if (glyf_flags & SCALED_COMPONENT_OFFSET)
                {
                  composite_glyph_element_transformation[4] *= composite_glyph_element_transformation[0];
                  composite_glyph_element_transformation[5] *= composite_glyph_element_transformation[3];
                }
              }
              else
              {
                matched_points = true; // This is a legacy feature, often unsupported in simple parsers
              }

              // Skip instructions
              if (glyf_flags & WE_HAVE_INSTRUCTIONS)
              {
                uint16 num_instructions = 0;
                get2b(&num_instructions, data + current_offset);
                current_offset += sizeof(uint16);
                current_offset += sizeof(uint8) * num_instructions;
              }

              // 4. Load the Component Glyph
              if (glyph_loaded[glyphIndex] == false)
              {
                // Recursively parse the component if not loaded
                if (self(glyphIndex, self) < 0)
                {
                  logError("ttf-parser: bad glyph index %d in composite glyph ", glyphIndex);
                  continue;
                }
              }

              auto glyph_reverse_map_find = glyph_reverse_map.find(glyphIndex);
              if (glyph_reverse_map_find == glyph_reverse_map.end())
              {
                logError("ttf-parser: composite glyph of an unseen glyph", glyphIndex);
                continue;
              }

              const auto glyph_character_index = glyph_reverse_map_find->second;
              if (glyph_character_index == 0)
                continue;

              Glyph& composite_glyph_element = font_data->glyphs[glyph_character_index];

              // 5. Transform and Copy Curves
              // Lambda to apply affine transformation to the new Curve struct
              auto transform_curve = [&composite_glyph_element_transformation](const Curve& _in) -> Curve
              {
                Curve out;
                const float* m = composite_glyph_element_transformation;

                // Transform Start
                out.start.x() = _in.start.x() * m[0] + _in.start.y() * m[1] + m[4];
                out.start.y() = _in.start.x() * m[2] + _in.start.y() * m[3] + m[5];

                // Transform Control
                out.control.x() = _in.control.x() * m[0] + _in.control.y() * m[1] + m[4];
                out.control.y() = _in.control.x() * m[2] + _in.control.y() * m[3] + m[5];

                // Transform End
                out.end.x() = _in.end.x() * m[0] + _in.end.y() * m[1] + m[4];
                out.end.y() = _in.end.x() * m[2] + _in.end.y() * m[3] + m[5];

                out.is_curve = _in.is_curve;
                return out;
              };

              uint32 composite_glyph_path_count = uint32(composite_glyph_element.path_list.size());
              for (uint32 glyph_point_index = 0; glyph_point_index < composite_glyph_path_count; glyph_point_index++)
              {
                FVector<Curve>& current_curves_list      = composite_glyph_element.path_list[glyph_point_index].geometry;
                uint32 composite_glyph_path_curves_count = uint32(current_curves_list.size());
                Path new_path;

                if (matched_points == false)
                {
                  for (uint32 k = 0; k < composite_glyph_path_curves_count; k++)
                  {
                    new_path.geometry.emplace_back(transform_curve(current_curves_list[k]));
                  }
                }
                else
                {
                  logError("ttf-parser: unsupported matched points in ttf composite glyph");
                  continue;
                }
                current_glyph.path_list.emplace_back(new_path);
              }
            } while (glyf_flags & MORE_COMPONENTS);
          }
        }
        glyph_loaded[i] = true;
        return 0;
      };

      for (uint16 i = 0; i < max_profile.numGlyphs; i++)
      {
        parse_glyph(i, parse_glyph);
      }

      delete[] glyph_loaded;

      //Kearning table
      font_data->has_kerning_table = kern_offset ? true : false;
      if (kern_offset)
      {
        uint32 current_offset = kern_offset;
        uint16 kern_table_version, num_kern_subtables;
        get2b(&kern_table_version, data + current_offset);
        current_offset += sizeof(uint16);
        get2b(&num_kern_subtables, data + current_offset);
        current_offset += sizeof(uint16);
        uint16 kern_length       = 0;
        uint32 kern_start_offset = current_offset;
        for (uint16 kern_subtable_index = 0; kern_subtable_index < num_kern_subtables; kern_subtable_index++)
        {
          uint16 kern_version, kern_converage;
          current_offset    = kern_start_offset + kern_length;
          kern_start_offset = current_offset;
          get2b(&kern_version, data + current_offset);
          current_offset += sizeof(uint16);
          get2b(&kern_length, data + current_offset);
          current_offset += sizeof(uint16);
          if (kern_version != 0)
          {
            current_offset += kern_length - sizeof(uint16) * 3;
            continue;
          }
          get2b(&kern_converage, data + current_offset);
          current_offset += sizeof(uint16);

          uint16 num_kern_pairs;
          get2b(&num_kern_pairs, data + current_offset);
          current_offset += sizeof(uint16);
          current_offset += sizeof(uint16) * 3;
          for (uint16 kern_index = 0; kern_index < num_kern_pairs; kern_index++)
          {
            uint16 kern_left, kern_right;
            int16 kern_value;
            get2b(&kern_left, data + current_offset);
            current_offset += sizeof(uint16);
            get2b(&kern_right, data + current_offset);
            current_offset += sizeof(uint16);
            get2b(&kern_value, data + current_offset);
            current_offset += sizeof(int16);

            const uint32 kern_left_character_index  = glyph_reverse_map[kern_left];
            const uint32 kern_right_character_index = glyph_reverse_map[kern_right];

            font_data->kerning_table[(uint64_t(kern_left_character_index) << 32) | uint64_t(kern_right_character_index)] = kern_value;
          }
        }
      }

      font_data->meta_data.unitsPerEm = head_table.unitsPerEm;
      font_data->meta_data.Ascender   = hhea_table.Ascender;
      font_data->meta_data.Descender  = hhea_table.Descender;
      font_data->meta_data.LineGap    = hhea_table.LineGap;

      return 0;
    }

    int16 get_kerning_offset(TTFFontData* font_data, uint32 left_glyph, uint32 right_glyph)
    {
      if (font_data->has_kerning_table)
      {
        auto kern_data = font_data->kerning_table.find((uint64_t(left_glyph) << 32) | uint64_t(right_glyph));
        return (kern_data == font_data->kerning_table.end()) ? 0 : kern_data->second;
      }
      else
        return 0;
    }
  }
}
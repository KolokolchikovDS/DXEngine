module;
#include <stdint.h>
#include <map>
#include <unordered_map>
#include <vector>
#include <fstream>

#ifdef _DEBUG
#include <stdio.h>
#define TTFDEBUG_PRINT(...) printf(__VA_ARGS__)
#else
#define TTFDEBUG_PRINT(...) {}
#endif


export module Engine.Runtime.Assets.Tools.TTFParser;


namespace asset
{
  namespace ttf
  {
    //Font structures
    export struct float_v2
    {
      float x, y;
    };

    export struct float_v4
    {
      float data[4];
    };

    export struct int16_v2
    {
      int16_t x, y;
    };

    export struct Curve
    {
      float_v2 p0;
      float_v2 p1;
      float_v2 c; //control point if is_curve
      bool is_curve;
    };

    export struct Path
    {
      std::vector<Curve> geometry;
    };

    export struct Glyph
    {
      uint32_t character;
      int16_t glyph_index;
      int16_t num_contours;
      std::vector<Path> path_list;
      uint16_t advance_width;
      int16_t left_side_bearing;
      int16_t bounding_box[4];
      float_v2 glyph_center;
    };

    export struct FontMetaData
    {
      uint16_t unitsPerEm;
      int16_t Ascender;
      int16_t Descender;
      int16_t LineGap;
    };

    export struct FontData
    {
      struct FontNameData
      {
        uint16_t platformID;
        uint16_t encodingID;
        uint16_t languageID;

        std::string font_family;
        std::string font_style;

        uint64_t to_uint64() const;

        void from_uint64(uint64_t _value);
      };

      std::vector<FontNameData> font_names;

      std::unordered_map<uint64_t, std::vector<std::string>> name_table; //name table per language or platform

      bool has_kearning_table = false;
      std::unordered_map<uint64_t, int16_t> kearning_table;

      std::unordered_map<uint32_t, Glyph> glyphs;
      FontMetaData meta_data;
    };

    //For async file read
    using TTF_FONT_PARSER_CALLBACK = void(*)(void*, void*, int);
    export struct FileAccessDataPack
    {
      TTF_FONT_PARSER_CALLBACK callback;
      FontData* font_data;
      void* args;
    };

    //Function definitions

    export int8_t parse_file(const char* file_name, FontData* font_data, TTF_FONT_PARSER_CALLBACK callback, void* args);
    export int8_t parse_data(const char* data, FontData* font_data);
    export int16_t get_kearning_offset(FontData* font_data, uint32_t left_glyph, uint32_t right_glyph);
  }
}
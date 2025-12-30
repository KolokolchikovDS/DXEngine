module;
#include <unordered_map>
#include <vector>
#include <fstream>

export module Engine.Runtime.Assets.Tools.TTFParser;

import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;

namespace asset
{
  namespace ttf
  {
    export struct int16_v2
    {
      int16 x{};
      int16 y{};
    };

    export struct Curve
    {
      Vec2 p0{};
      Vec2 p1{};
      Vec2 c{}; //control point if is_curve
      bool is_curve{};
    };

    export struct Path
    {
      FVector<Curve> geometry;
    };

    export struct Glyph
    {
      uint32 character{};
      int16 glyph_index{};
      int16 num_contours{};
      FVector<Path> path_list;
      uint16 advance_width{};
      int16 left_side_bearing{};
      int16 bounding_box[4]{};
      Vec2 glyph_center{};
    };

    export struct FontMetaData
    {
      uint16 unitsPerEm{};
      int16 Ascender{};
      int16 Descender{};
      int16 LineGap{};
    };

    export struct FontData
    {
      struct FontNameData
      {
        uint16 platformID{};
        uint16 encodingID{};
        uint16 languageID{};

        FString font_family;
        FString font_style;

        uint64 to_uint64() const;

        void from_uint64(uint64 _value);
      };

      FVector<FontNameData> font_names;

      FHashMap<uint64, FVector<FString>> name_table; //name table per language or platform

      bool has_kerning_table = false;
      FHashMap<uint64, int16> kerning_table;

      FHashMap<uint32, Glyph> glyphs;
      FontMetaData meta_data;
    };

    //Function definitions
    export int8 parse_file(const char* file_name, FontData* font_data);
    export int8 parse_data(const char* data, FontData* font_data);
    export int16 get_kerning_offset(FontData* font_data, uint32_t left_glyph, uint32_t right_glyph);
  }
}
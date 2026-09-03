module;
#include <oneapi/tbb/scalable_allocator.h>

export module Engine.Foundation.TextTypes;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;

export namespace core
{
 using GlyphVertexType   = Vec2;
 using GlyphTriangleType = Vec3UI;
  
  enum class EGlyphPrimitiveType : uint32
  {
    Solid = 0,
    Convex = 1,
    Concave = 2
  };

  struct GlyphRenderItem
  {
    uint32 vertexBaseIndex{};
    uint32 triangleBaseIndex{};
    uint32 vertexCount{};
    uint32 primitiveCount{};

    bool operator==(const GlyphRenderItem&) const noexcept = default;
  };

  struct CharacterRenderPayload
  {
    Vec2 pos;
    float scale;
    uint32 glyphIndex;
    uint32 glyphletCount = 1;
  };

  struct GlyphMeshData
  {
    FVector<Vec2> vertices;
    FVector<Vec3UI> triangles;
    FVector<EGlyphPrimitiveType> primitiveTypes;
  };

  struct FontRawMetaData
  {
    uint16 unitsPerEm{};
    int16 ascender{};
    int16 descender{};
    int16 lineGap{};

    bool operator==(const FontRawMetaData&) const noexcept = default;
  };

  struct FontMetaData
  {
    uint16 unitsPerEm{};
    float ascender{};
    float descender{};
    float lineGap{};

    bool operator==(const FontMetaData&) const noexcept = default;
  };

  struct GlyphLayoutData
  {
    float advanceWidth{};
    float leftSideBearing{};
    Vec2 glyphCenter{};
  };

  struct GlyphRawData
  {
    FVector<GlyphMeshData> meshlets;
    GlyphLayoutData layout;
  };

  using Unicode = uint32;

  struct FontRawData
  {
    FString name;
    FHashFlatMap<Unicode, GlyphRawData> glyphsRawData;
    FontRawMetaData metaData;
    FHashFlatMap<uint64, int16> kerningTable;

    bool operator==(const FontRawData& rhs) const noexcept
    {
      return metaData == rhs.metaData && name == rhs.name;
    }
  };

  using GlyphletBufferIndex = uint32;

  struct GlyphRenderData
  {
    GlyphLayoutData layout;
    GlyphletBufferIndex index;
    uint32 glyphletCount = 1;
  };

  struct FontData
  {
    FString name;
    FontMetaData metaData;
    FHashFlatMap<Unicode, GlyphRenderData> glyphsRenderData;
    FHashFlatMap<uint64, float> kerningTable;
    GlyphRenderData missingGlyph{}; // .notdef-like stub for codepoints absent from the font

    bool operator==(const FontData& rhs) const noexcept
    {
      return name == rhs.name && metaData == rhs.metaData;
    }
  };

  struct GpuFontData
  {
    FVector<GlyphVertexType> vertices;
    FVector<GlyphTriangleType> triangles;
    FVector<EGlyphPrimitiveType> primitiveTypes;
    FVector<GlyphRenderItem> glyphRenderItems;
  };

  struct BakedTextLine
  {
    FVector<CharacterRenderPayload> glyphs;
    float width;
  };

  enum class EHorizontalAlign : uint8
  {
    Left,
    Right,
    Center,
  };
}
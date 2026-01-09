module;
#include <oneapi/tbb/scalable_allocator.h>

export module Engine.Foundation.TextTypes;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;

export namespace core
{
  enum class EGlyphPrimitiveType : uint32
  {
    Solid = 0,
    Convex = 1,
    Concave = 2
  };

  struct SGlyphletInfo
  {
    uint32 vertexBaseIndex{};
    uint32 triangleBaseIndex{};
    uint32 vertexCount{};
    uint32 primitiveCount{};

    bool operator==(const SGlyphletInfo&) const noexcept = default;
  };

  struct SCharacterRenderInfo
  {
    Vec2 pos; // TODO: should be replace to the half float
    float scale; // uniform scale TODO: should be replace to the half float
    uint32 glyphIndex;
  };

  struct SGlyphMeshData
  {
    FVector<Vec2> vertices;
    FVector<Vec3UI> triangles;
    FVector<EGlyphPrimitiveType> primitiveTypes;
  };

  struct SFontRawMetaData
  {
    uint16 unitsPerEm{};
    int16 ascender{};
    int16 descender{};
    int16 lineGap{};

    bool operator==(const SFontRawMetaData&) const noexcept = default;
  };

  struct SFontMetaData
  {
    uint16 unitsPerEm{};
    float ascender{};
    float descender{};
    float lineGap{};

    bool operator==(const SFontMetaData&) const noexcept = default;
  };

  struct SGlyphLayoutData
  {
    float advanceWidth{};
    float leftSideBearing{};
    Vec2 glyphCenter{};
  };

  struct SGlyphRawData
  {
    SGlyphMeshData mesh;
    SGlyphLayoutData layout;
  };

  using Unicode = uint32;

  struct SFontRawData
  {
    FString name;
    FHashFlatMap<Unicode, SGlyphRawData> glyphsRawData;
    SFontRawMetaData metaData;
    FHashFlatMap<uint64, int16> kerningTable;

    bool operator==(const SFontRawData& rhs) const noexcept
    {
      return metaData == rhs.metaData && name == rhs.name;
    }
  };

  using GlyphletBufferIndex = uint32;

  struct SGlyphRenderData
  {
    SGlyphLayoutData layout;
    GlyphletBufferIndex index;
  };

  struct SFontData
  {
    FString name;
    SFontMetaData metaData;
    FHashFlatMap<Unicode, SGlyphRenderData> glyphsRenderData;
    FHashFlatMap<uint64, float> kerningTable;

    bool operator==(const SFontData& rhs) const noexcept
    {
      return name == rhs.name && metaData == rhs.metaData;
    }
  };

  struct SBakedText
  {
    FVector<SCharacterRenderInfo> glyphs;
    Vec2 leftUpCorner;
    Vec2 rightBottomCorner;
  };

  enum class EHorizontalAlign : uint8
  {
    Left,
    Right,
    Center,
  };

  struct STextLayoutOptions
  {
    Vec2 startPosition = {0.0f, 0.0f};
    float fontSize     = 32.0f;
    float spaceOffset  = 0.3f;
  };
}
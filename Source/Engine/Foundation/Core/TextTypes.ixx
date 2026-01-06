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
    uint32 vertexBaseIndex;
    uint32 triangleBaseIndex;
    uint32 vertexCount;
    uint32 primitiveCount;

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

  struct SFontMetaData
  {
    uint16 unitsPerEm{};
    int16 ascender{};
    int16 descender{};
    int16 lineGap{};

    bool operator==(const SFontMetaData&) const noexcept = default;
  };

  struct SFontRawData
  {
    FString name;
    FHashFlatMap<uint32, SGlyphMeshData> glyphMeshes;
    SFontMetaData metaData;

    bool operator==(const SFontRawData& rhs) const noexcept
    {
      return metaData == rhs.metaData && name == rhs.name && glyphMeshes.size() == rhs.glyphMeshes.size();
    }
  };
  
  struct SGlyphRenderData
  {
    SGlyphRenderData(SGlyphletInfo info, uint32 index)
      : glyphletInfo{info},
        gpuBufferIndex{index}
    {
    }

    SGlyphletInfo glyphletInfo;
    uint32 gpuBufferIndex;

    bool operator==(const SGlyphRenderData& rhs) const noexcept
    {
      return glyphletInfo == rhs.glyphletInfo && gpuBufferIndex == rhs.gpuBufferIndex;
    }
  };

  using Unicode = uint32;
  
  struct SFontData
  {
    FString name;
    SFontMetaData metaData;
    FHashFlatMap<Unicode, SGlyphRenderData> glyphMeshes;

    bool operator==(const SFontData& rhs) const noexcept
    {
      return name == rhs.name && metaData == rhs.metaData && glyphMeshes.size() == rhs.glyphMeshes.size();
    }
  };
}
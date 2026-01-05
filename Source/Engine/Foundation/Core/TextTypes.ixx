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
  };
  
  struct SCharacterRenderInfo
  {
    Vec2 pos;  // TODO: should be replace to the half float
    float scale;  // uniform scale TODO: should be replace to the half float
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
    int16 Ascender{};
    int16 Descender{};
    int16 LineGap{};
  };

  struct SFontData
  {
    FString name;
    FHashFlatMap<uint32, SGlyphMeshData> glyphMeshes;
    SFontMetaData metaData;
  };
}
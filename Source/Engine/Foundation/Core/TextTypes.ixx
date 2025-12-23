export module Engine.Foundation.TextTypes;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;

namespace core
{
  enum class EPrimitiveType : uint32
  {
    Solid = 0,
    Convex = 1,
    Concave = 2
  };
  
  struct SGlyphInfo
  {
    uint32 vertexBaseIndex; 
    uint32 triangleBaseIndex; 
    uint32 vertexCount; 
    uint32 primitiveCount;
  };
  
  struct SCharacterRenderInfo
  {
    Vec2 pos; 
    Vec2 scale; 
    uint32 color; 
    uint32 glyphIndex;
  };
}
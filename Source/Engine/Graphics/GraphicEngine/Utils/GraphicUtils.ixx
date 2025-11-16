module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.Utils;
import Engine.Foundation.AssetTypes;
import Engine.Foundation.CoreTypes;
import <string>;
import <cassert>;

namespace gfx
{
  export nvrhi::VertexAttributeDesc createVertexAttributeDesc(EVertexAttribute attribute, std::string_view name, int32 bufferIndex)
  {
    nvrhi::VertexAttributeDesc result = {};
    result.name                       = name;
    result.bufferIndex                = bufferIndex;
    result.arraySize                  = 1;

    switch (attribute)
    {
    case EVertexAttribute::Position:
    {
      result.format        = nvrhi::Format::RGB32_FLOAT;
      result.elementStride = sizeof(SVertex::pos);
      break;
    }
    case EVertexAttribute::Normal:
    {
      result.format        = nvrhi::Format::RGB32_FLOAT;
      result.elementStride = sizeof(SVertex::normal);
      break;
    }
    case EVertexAttribute::Tangent:
    {
      result.format        = nvrhi::Format::RGB32_FLOAT;
      result.elementStride = sizeof(SVertex::tangent);
      break;
    }
    case EVertexAttribute::TexCoord:
    {
      result.format        = nvrhi::Format::RG32_FLOAT;
      result.elementStride = sizeof(SVertex::texUV);
      break;
    }
    default:
      assert(false && "Unsupported EVertexAttribute in createVertexAttributeDesc");
    }
    return result;
  }
}
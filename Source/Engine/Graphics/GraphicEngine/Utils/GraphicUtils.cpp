module;
#include <cstddef>
module Engine.Graphics.GraphicsEngine.Utils;
import <cassert>;


nvrhi::VertexAttributeDesc gfx::createVertexAttributeDesc(EVertexAttribute attribute, std::string_view name, int32 bufferIndex)
{
  nvrhi::VertexAttributeDesc result = {};
  result.name                       = name;
  result.arraySize                  = 1;
  result.bufferIndex                = bufferIndex;
  result.elementStride = sizeof(SVertex);

  switch (attribute)
  {
  case EVertexAttribute::Position:
  {
    result.format        = nvrhi::Format::RGB32_FLOAT;
    result.offset        = offsetof(SVertex, pos);
    break;
  }
  case EVertexAttribute::Normal:
  {
    result.format        = nvrhi::Format::RGB32_FLOAT;
    result.offset        = offsetof(SVertex, normal);
    break;
  }
  case EVertexAttribute::Tangent:
  {
    result.format        = nvrhi::Format::RGB32_FLOAT;
    result.offset        = offsetof(SVertex, tangent);
    break;
  }
  case EVertexAttribute::TexCoord:
  {
    result.format        = nvrhi::Format::RG32_FLOAT;
    result.offset        = offsetof(SVertex, texUV);
    break;
  }
  default:
    assert(false && "Unsupported EVertexAttribute in createVertexAttributeDesc");
  }
  return result;
}
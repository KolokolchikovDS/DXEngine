module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Utils;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;
import <string>;

import Engine.Foundation.Logger;


export namespace gfx
{
  nvrhi::VertexAttributeDesc createVertexAttributeDesc(core::EVertexAttribute attribute, std::string_view name, int32 bufferIndex)
  {
    nvrhi::VertexAttributeDesc result = {};
    result.name                       = name;
    result.arraySize                  = 1;
    result.bufferIndex                = bufferIndex;
    result.elementStride              = sizeof(core::SVertex);

    switch (attribute)
    {
    case core::EVertexAttribute::Position:
    {
      result.format = nvrhi::Format::RGB32_FLOAT;
      result.offset = offsetof(core::SVertex, pos);
      break;
    }
    case core::EVertexAttribute::Normal:
    {
      result.format = nvrhi::Format::RGB32_FLOAT;
      result.offset = offsetof(core::SVertex, normal);
      break;
    }
    case core::EVertexAttribute::Tangent:
    {
      result.format = nvrhi::Format::RGB32_FLOAT;
      result.offset = offsetof(core::SVertex, tangent);
      break;
    }
    case core::EVertexAttribute::TexCoord:
    {
      result.format = nvrhi::Format::RG32_FLOAT;
      result.offset = offsetof(core::SVertex, texUV);
      break;
    }
    default:
      assert(false && "Unsupported EVertexAttribute in createVertexAttributeDesc");
    }
    return result;
  }

  bool checkShaderHandle(nvrhi::ShaderHandle handle, std::string_view shaderName)
  {
    if (handle)
    {
      logInfo("Created shader with name: ", shaderName.data());
      return true;
    }
    logError("Failed to create shader with name: ", shaderName.data());
    return false;
  }
}
module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Utils;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;
import <string>;


namespace gfx
{
  export nvrhi::VertexAttributeDesc createVertexAttributeDesc(EVertexAttribute attribute, std::string_view name, int32 bufferIndex);
}
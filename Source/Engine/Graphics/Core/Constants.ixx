module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Core.Constants;
import Engine.Foundation.CoreTypes;

export namespace gfx
{
  constexpr auto c_indexBufferFormat = nvrhi::Format::R32_UINT;
}
module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Core.Types;


namespace gfx
{
  export struct SMeshBuffers
  {
    nvrhi::BufferHandle vertexBuffer;
    nvrhi::BufferHandle indexBuffer;
  };


}
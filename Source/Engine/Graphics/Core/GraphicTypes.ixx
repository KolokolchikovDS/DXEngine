module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Core.Types;

import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;


export namespace gfx
{
  struct SMeshBuffers
  {
    nvrhi::BufferHandle vertexBuffer;
    nvrhi::BufferHandle indexBuffer;
  };

  struct alignas(256) SFrameConstants
  {
    Matrix view;
    Matrix proj;
    Matrix viewProj;
  };
  
  struct SInstanceIndex
  {
    int32 index;
  };
  
}
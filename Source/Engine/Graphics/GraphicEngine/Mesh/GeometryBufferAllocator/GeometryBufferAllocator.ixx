module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.BufferAllocator;

namespace gfx
{
  class CBufferAllocator
  {
  public:
    CBufferAllocator();


  private:
    nvrhi::DeviceHandle m_rhiDevice;
    
  };
}
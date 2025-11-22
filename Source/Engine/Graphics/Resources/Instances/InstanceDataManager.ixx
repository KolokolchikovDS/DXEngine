module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.InstanceDataManager;


namespace gfx
{
  class CInstanceDataManager
  {
  public:
    CInstanceDataManager() = default;

    nvrhi::BufferHandle instanceBuffer() const { return m_instanceDataBuffer; }

  private:
    nvrhi::BufferHandle m_instanceDataBuffer;
  };
}
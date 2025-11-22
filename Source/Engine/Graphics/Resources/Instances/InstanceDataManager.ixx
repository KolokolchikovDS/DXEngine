module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.InstanceDataManager;


namespace gfx
{
  class CInstanceDataManager
  {
  public:
    CInstanceDataManager() = default;

  private:

    nvrhi::BufferHandle m_drawItemConstantBuffer;
  };
}
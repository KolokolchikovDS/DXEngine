module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.InstanceDataManager;


namespace gfx
{
  export class CInstanceDataManager
  {
  public:
    explicit CInstanceDataManager(nvrhi::IDevice* device)
      : m_device{device}
    {
    }

    nvrhi::BufferHandle instanceBuffer() const { return m_instanceDataBuffer; }

  private:
    nvrhi::DeviceHandle m_device;
    
    nvrhi::BufferHandle m_instanceDataBuffer;
  };
}
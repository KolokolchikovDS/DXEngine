module;
#include <windef.h>

export module Engine.Graphics.RHI.DX12.RenderDevice;
import Engine.Graphics.RHI.DX12.Device;

namespace dx12
{
  class CD3D12RenderDevice
  {
    CD3D12Device m_device;
    CommandManager mCommandManager;
    ResourceManager mResourceManager;
    Renderer mRenderer;

  public:
    explicit CD3D12RenderDevice(HWND windowHandle)
    {
      
    }
    ~CD3D12RenderDevice();
    CD3D12RenderDevice(const CD3D12RenderDevice&) = delete;
    CD3D12RenderDevice& operator=(const CD3D12RenderDevice&) = delete;
    CD3D12RenderDevice(const CD3D12RenderDevice&& rhs) = delete;
    CD3D12RenderDevice& operator=(const CD3D12RenderDevice&& rhs) = delete;

  private:
    void initialize();
  };
}


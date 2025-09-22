module;
#include <nvrhi/d3d12.h>
export module Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.RHI.DX12.MessageCallback;
import Engine.Graphics.RHI.DX12.NativeDevice;
import Engine.Graphics.RHI.DX12.NativeFactory;
import Engine.Graphics.RHI.DX12.NativeQueue;
export import Engine.Graphics.RHI.DX12.CreationParameters;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;
import <memory>;

namespace dx12
{
  export class CD3D12DeviceManager
  {
  public:
    explicit CD3D12DeviceManager(HWND windowHandle, int32 width, int32 height, bool startFullscreen);

    ~CD3D12DeviceManager() = default;

    nvrhi::IDevice* getRhiDevice() {return m_rhiDevice;}
    const nvrhi::IDevice* getRhiDevice() const {return m_rhiDevice;}

    CD3D12NativeFactory& getNativeFactory() {return m_factory;}
    const CD3D12NativeFactory& getNativeFactory() const {return m_factory;}

    CD3D12NativeDevice& getNativeDevice() {return m_device;}
    const CD3D12NativeDevice& getNativeDevice() const {return m_device;}

    CD3D12GraphicsQueue& getGraphicQueue() {return m_graphicsQueue;}
    const CD3D12GraphicsQueue& getGraphicQueue() const {return m_graphicsQueue;}
    
  private:
    void createRhiDevice();
    
    CD3D12NativeFactory m_factory;
    CD3D12NativeDevice m_device;
    CD3D12GraphicsQueue m_graphicsQueue;
    CD3D12MessageCallBack m_messageCallback{};
    nvrhi::DeviceHandle m_rhiDevice;
  };
}
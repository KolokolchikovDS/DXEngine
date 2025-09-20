module;
#include <nvrhi/d3d12.h>
export module Engine.Graphics.RHI.DX12.DeviceManager;
import :MessageCallback;
import :NativeDevice;
import :NativeFactory;
import :NativeQueue;
import :FrameManager;
export import :CreationParameters;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;
import <memory>;

namespace dx12
{
  export class CD3D12DeviceManager
  {
  public:
    explicit CD3D12DeviceManager(const SDeviceCreationParameters& deviceParams);
    ~CD3D12DeviceManager() = default;

    nvrhi::IDevice* getDevice() const;

    bool beginFrame();
    bool render();
    bool endFrame();

    
  private:
    void createNvrhiDevice();

    
    SDeviceCreationParameters m_deviceParams;
    CD3D12NativeFactory m_factory;
    CD3D12NativeDevice m_device;
    CD3D12GraphicsQueue m_pGraphicsQueue;
    CD3D12MessageCallBack m_messageCallback{};
    nvrhi::DeviceHandle m_nvrhiDevice;
    std::unique_ptr<CD3D12FrameManager> m_pFrameManager;
    
  };
}
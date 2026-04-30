module;
#include <d3d12.h>
#include <nvrhi/d3d12.h>
#include <nvrhi/utils.h>
#include <nvrhi/validation.h>
export module Engine.Graphics.RHI.DX12.DeviceManager;
export import Engine.Graphics.RHI.DX12.CreationParameters;
import Engine.Graphics.RHI.DX12.MessageCallback;
import Engine.Graphics.RHI.DX12.NativeDevice;
import Engine.Graphics.RHI.DX12.NativeFactory;
import Engine.Graphics.RHI.DX12.NativeQueue;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;

import <memory>;


namespace dx12
{
  export class CD3D12DeviceManager
  {
  public:
    CD3D12DeviceManager()
      : m_device{m_factory.get()},
        m_graphicsQueue(m_device.get())
    {
      nvrhi::d3d12::DeviceDesc deviceDesc;
      deviceDesc.errorCB               = &m_messageCallback;
      deviceDesc.pDevice               = m_device.get();
      deviceDesc.pGraphicsCommandQueue = m_graphicsQueue.get();
      m_rhiDevice                      = nvrhi::d3d12::createDevice(deviceDesc);

#if defined(_DEBUG)
      nvrhi::DeviceHandle nvrhiValidationLayer = nvrhi::validation::createValidationLayer(m_rhiDevice);
      m_rhiDevice                              = nvrhiValidationLayer;
#endif
    }

    nvrhi::DeviceHandle rhiDevice() { return m_rhiDevice; }
    nvrhi::DeviceHandle rhiDevice() const { return m_rhiDevice; }

    CD3D12NativeFactory& nativeFactory() { return m_factory; }
    const CD3D12NativeFactory& nativeFactory() const { return m_factory; }

    CD3D12NativeDevice& nativeDevice() { return m_device; }
    const CD3D12NativeDevice& nativeDevice() const { return m_device; }

    CD3D12GraphicsQueue& graphicQueue() { return m_graphicsQueue; }
    const CD3D12GraphicsQueue& graphicQueue() const { return m_graphicsQueue; }

  private:
    CD3D12NativeFactory m_factory;
    CD3D12NativeDevice m_device;
    CD3D12GraphicsQueue m_graphicsQueue;
    CD3D12MessageCallBack m_messageCallback{};
    nvrhi::DeviceHandle m_rhiDevice;
  };
}
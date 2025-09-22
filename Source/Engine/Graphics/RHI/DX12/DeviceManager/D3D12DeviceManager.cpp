module;
#include <d3d12.h>
#include <nvrhi/d3d12.h>
#include <nvrhi/utils.h>
#include <nvrhi/validation.h>

module Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Graphics.RHI.DX12.CheckError;
import Engine.Graphics.RHI.DX12.NativeFactory;
import Engine.Graphics.RHI.DX12.NativeDevice;
import Engine.Graphics.RHI.DX12.NativeQueue;
import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.CreationParameters;
import Engine.Foundation.Logger;
import Engine.Foundation.CoreTypes;
import <memory>;


dx12::CD3D12DeviceManager::CD3D12DeviceManager(HWND windowHandle, int32 width, int32 height, bool startFullscreen)
  : m_device{m_factory.get()},
    m_graphicsQueue(m_device.get())
{
  createRhiDevice();
}

void dx12::CD3D12DeviceManager::createRhiDevice()
{
  nvrhi::d3d12::DeviceDesc deviceDesc;
  deviceDesc.errorCB               = &m_messageCallback;
  deviceDesc.pDevice               = m_device.get();
  deviceDesc.pGraphicsCommandQueue = m_graphicsQueue.get();
  m_rhiDevice                    = nvrhi::d3d12::createDevice(deviceDesc);

#if defined(_DEBUG)
  nvrhi::DeviceHandle nvrhiValidationLayer = nvrhi::validation::createValidationLayer(m_rhiDevice);
  m_rhiDevice                            = nvrhiValidationLayer;
#endif
}
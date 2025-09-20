module;
#include <d3d12.h>
#include <nvrhi/d3d12.h>
#include <nvrhi/utils.h>
#include <nvrhi/validation.h>

module Engine.Graphics.RHI.DX12.DeviceManager;
import :CheckError;
import :NativeFactory;
import :NativeDevice;
import :NativeQueue;
import :FrameManager;
import :CreationParameters;
import Engine.Foundation.Logger;
import Engine.Foundation.CoreTypes;
import <memory>;


dx12::CD3D12DeviceManager::CD3D12DeviceManager(HWND windowHandle, int32 width, int32 height, bool startFullscreen)
  : m_device{m_factory.get()},
    m_graphicsQueue(m_device.get())
{
  createNvrhiDevice();

  SBackBufferParams backBufferParams;
  backBufferParams.windowHandle     = windowHandle;
  backBufferParams.backBufferWidth  = width;
  backBufferParams.backBufferHeight = height;
  backBufferParams.startFullscreen  = startFullscreen;
  m_frameManager                   = std::make_unique<CD3D12FrameManager>(backBufferParams, m_nvrhiDevice.Get(), m_factory, m_device, m_graphicsQueue);
}


nvrhi::IDevice* dx12::CD3D12DeviceManager::getDevice() const
{
  return m_nvrhiDevice;
}

bool dx12::CD3D12DeviceManager::beginFrame()
{
  return m_frameManager->beginFrame();
}

bool dx12::CD3D12DeviceManager::render()
{
  nvrhi::CommandListHandle cmdList = m_frameManager->currentCommandList();
  cmdList->open();

  nvrhi::FramebufferHandle currentFrameBuffer = m_frameManager->currentFrameBuffer();

  nvrhi::utils::ClearColorAttachment(cmdList, currentFrameBuffer, 0, nvrhi::Color(0.23f, 0.55f, 0.55f, 1.0f));
  
  cmdList->close();
  m_nvrhiDevice->executeCommandList(cmdList);

  return true;
}

bool dx12::CD3D12DeviceManager::endFrame()
{
  return m_frameManager->endFrame(m_graphicsQueue);
}


void dx12::CD3D12DeviceManager::createNvrhiDevice()
{
  nvrhi::d3d12::DeviceDesc deviceDesc;
  deviceDesc.errorCB               = &m_messageCallback;
  deviceDesc.pDevice               = m_device.get();
  deviceDesc.pGraphicsCommandQueue = m_graphicsQueue.get();
  m_nvrhiDevice                    = nvrhi::d3d12::createDevice(deviceDesc);

#if defined(_DEBUG)
  nvrhi::DeviceHandle nvrhiValidationLayer = nvrhi::validation::createValidationLayer(m_nvrhiDevice);
  m_nvrhiDevice                            = nvrhiValidationLayer;
#endif
}
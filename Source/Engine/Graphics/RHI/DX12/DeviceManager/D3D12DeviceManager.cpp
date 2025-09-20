module;
#include <d3d12.h>
#include <dxgi1_6.h>
#include <nvrhi/d3d12.h>
#include <nvrhi/utils.h>
#include <nvrhi/validation.h>

module Engine.Graphics.RHI.DX12.DeviceManager;
import :CheckError;
import :NativeFactory;
import :NativeDevice;
import :NativeQueue;
import :FrameManager;
import Engine.Foundation.Logger;
import Engine.Foundation.CoreTypes;
import <memory>;


dx12::CD3D12DeviceManager::CD3D12DeviceManager(const SDeviceCreationParameters& deviceParams)
  : m_deviceParams(deviceParams),
    m_device{m_factory.get()},
    m_pGraphicsQueue(m_device.get())
{
  createNvrhiDevice();

  SBackBufferParams backBufferParams;
  backBufferParams.windowHandle = m_deviceParams.windowHandle;
  backBufferParams.backBufferWidth = m_deviceParams.backBufferWidth;
  backBufferParams.backBufferHeight = m_deviceParams.backBufferHeight;
  m_pFrameManager = std::make_unique<CD3D12FrameManager>(backBufferParams, m_nvrhiDevice.Get(), m_factory, m_device,  m_pGraphicsQueue);
}


nvrhi::IDevice* dx12::CD3D12DeviceManager::getDevice() const
{
  return m_nvrhiDevice;
}

bool dx12::CD3D12DeviceManager::beginFrame()
{
  return m_pFrameManager->beginFrame();
}

bool dx12::CD3D12DeviceManager::render()
{
  nvrhi::CommandListHandle cmdList = m_pFrameManager->currentCommandList();
  cmdList->open();

  nvrhi::FramebufferHandle currentFrameBuffer = m_pFrameManager->currentFrameBuffer();

  nvrhi::utils::ClearColorAttachment(cmdList, currentFrameBuffer, 0, nvrhi::Color(0.23f, 0.55f, 0.55f, 1.0f));


  cmdList->close();
  m_nvrhiDevice->executeCommandList(cmdList);

  return true;
}

bool dx12::CD3D12DeviceManager::endFrame()
{
  return m_pFrameManager->endFrame(m_pGraphicsQueue);
}


void dx12::CD3D12DeviceManager::createNvrhiDevice()
{
  nvrhi::d3d12::DeviceDesc deviceDesc;
  deviceDesc.errorCB               = &m_messageCallback;
  deviceDesc.pDevice               = m_device.get();
  deviceDesc.pGraphicsCommandQueue = m_pGraphicsQueue.get();
  m_nvrhiDevice                    = nvrhi::d3d12::createDevice(deviceDesc);

#if defined(_DEBUG)
  nvrhi::DeviceHandle nvrhiValidationLayer = nvrhi::validation::createValidationLayer(m_nvrhiDevice);
  m_nvrhiDevice                            = nvrhiValidationLayer;
#endif
}
module;
#include <nvrhi/d3d12.h>
#include <d3d12.h>
#include <dxgi1_6.h>
module Engine.Graphics.RHI.DX12.DeviceManager;
import :CheckError;
import Engine.Foundation.Logger;

dx12::CD3D12DeviceManager::CD3D12DeviceManager()
{
  createNativeDevice();
  createNativeCommandQueue();  
  nvrhi::d3d12::DeviceDesc deviceDesc;
  deviceDesc.errorCB               = &m_messageCallback;
  deviceDesc.pDevice               = m_pDevice;
  deviceDesc.pGraphicsCommandQueue = m_pGraphicsQueue;
  deviceDesc.pComputeCommandQueue  = m_pComputeQueue;
  deviceDesc.pCopyCommandQueue     = m_pCopyQueue;

  m_rhiDevice = nvrhi::d3d12::createDevice(deviceDesc);
}

void dx12::CD3D12DeviceManager::createNativeDevice()
{
  HRESULT hr;
  // enable debug layer
#if defined(_DEBUG)
  nvrhi::RefCountPtr<ID3D12Debug> debugInterface;
  hr = D3D12GetDebugInterface(IID_PPV_ARGS(&debugInterface));
  if (SUCCEEDED(hr))
  {
    debugInterface->EnableDebugLayer();
    logInfo("Enable Debug Layer");
  }
  else
    logError("failure when creating a debug interface");


  nvrhi::RefCountPtr<ID3D12Debug3> debugInterface3;
  hr = D3D12GetDebugInterface(IID_PPV_ARGS(&debugInterface3));
  if (SUCCEEDED(hr))
  {
    debugInterface3->SetEnableGPUBasedValidation(true);
    debugInterface3->SetEnableSynchronizedCommandQueueValidation(true);
    logInfo("Enable GPUBasedValidation and SynchronizedCommandQueueValidation");
  }

  nvrhi::RefCountPtr<ID3D12Debug5> debugInterface5;
  hr = D3D12GetDebugInterface(IID_PPV_ARGS(&debugInterface5));
  if (SUCCEEDED(hr))
  {
    debugInterface5->SetEnableAutoName(true);
    logInfo("Enable Auto Name D3D Objects on debug");
  }
#endif

  // create FACTORY
  UINT CreateFactoryFlags = 0;
#if defined(_DEBUG)
  CreateFactoryFlags = DXGI_CREATE_FACTORY_DEBUG;
#endif
  CreateDXGIFactory2(CreateFactoryFlags, IID_PPV_ARGS(&m_pFactory)) >> Check;

  // Create DEVICE
  D3D_FEATURE_LEVEL featureLevels[] = {D3D_FEATURE_LEVEL_12_1, D3D_FEATURE_LEVEL_12_0, D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};

  // try to create hardware device
  hr = D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_12_2, IID_PPV_ARGS(&m_pDevice));
  if (SUCCEEDED(hr))
    logInfo("Device was created with D3D_FEATURE_LEVEL_12_2");
  else
  {
    for (const auto& fLevel : featureLevels)
    {
      hr = D3D12CreateDevice(nullptr, fLevel, IID_PPV_ARGS(&m_pDevice));
      if (SUCCEEDED(hr))
      {
        logInfo("Device was created with D3D_FEATURE_LEVEL_12_1 or above");
        break;
      }
    }
    // if create hardware device is failed, try to create WARP device
    if (FAILED(hr))
    {
      nvrhi::RefCountPtr<IDXGIAdapter> pWarpAdapter;
      if (m_pFactory)
      {
        m_pFactory->EnumWarpAdapter(IID_PPV_ARGS(&pWarpAdapter)) >> Check;
        hr = D3D12CreateDevice(pWarpAdapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&m_pDevice));

        if (SUCCEEDED(hr))
          logInfo("Device was created as WARP");
        else
          logInfo("Device has not been created");
      }
    }
  }

  m_pDevice->SetName(L"Device");

#if defined(_DEBUG)
  nvrhi::RefCountPtr<ID3D12InfoQueue> pInfoQueue = nullptr;
  if (m_pDevice)
  {
    m_pDevice->QueryInterface(IID_PPV_ARGS(&pInfoQueue));
    if (pInfoQueue)
    {
      pInfoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, true) >> Check;
      pInfoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, true) >> Check;
      pInfoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, true) >> Check;
    }
  }
#endif
}


void dx12::CD3D12DeviceManager::createNativeCommandQueue()
{
  D3D12_COMMAND_QUEUE_DESC queueDesc;
  ZeroMemory(&queueDesc, sizeof(queueDesc));
  queueDesc.Flags    = D3D12_COMMAND_QUEUE_FLAG_NONE;
  queueDesc.Type     = D3D12_COMMAND_LIST_TYPE_DIRECT;
  queueDesc.NodeMask = 1;
  m_pDevice->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_pGraphicsQueue)) >> Check;
  m_pGraphicsQueue->SetName(L"Graphics Queue");

  queueDesc.Type = D3D12_COMMAND_LIST_TYPE_COMPUTE;
  m_pDevice->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_pComputeQueue)) >> Check;
  m_pComputeQueue->SetName(L"Compute Queue");

  queueDesc.Type = D3D12_COMMAND_LIST_TYPE_COPY;
  m_pDevice->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_pCopyQueue)) >> Check;
  m_pCopyQueue->SetName(L"Copy Queue");
}
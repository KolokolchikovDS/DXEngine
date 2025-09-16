module;
#include <nvrhi/d3d12.h>
#include <d3d12.h>
#include <dxgi1_6.h>
module Engine.Graphics.RHI.DX12.DeviceManager;
import :CheckError;
import Engine.Foundation.Logger;

dx12::CD3D12DeviceManager::CD3D12DeviceManager(const SDeviceCreationParameters& deviceParams)
  : m_deviceParams(deviceParams)
{
  createNativeDevice();
  createNativeCommandQueue();
  nvrhi::d3d12::DeviceDesc deviceDesc;
  deviceDesc.errorCB               = &m_messageCallback;
  deviceDesc.pDevice               = m_pDevice;
  deviceDesc.pGraphicsCommandQueue = m_pGraphicsQueue;
  deviceDesc.pComputeCommandQueue  = m_pComputeQueue;
  deviceDesc.pCopyCommandQueue     = m_pCopyQueue;
  m_rhiDevice                      = nvrhi::d3d12::createDevice(deviceDesc);
  createSwapChain();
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

  logInfo("Create Native Device");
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

  logInfo("Create Command Queues");
}

void dx12::CD3D12DeviceManager::createSwapChain()
{
  ZeroMemory(&m_swapChainDesc, sizeof(m_swapChainDesc));
  m_swapChainDesc.Width              = m_deviceParams.windowWidth;
  m_swapChainDesc.Height             = m_deviceParams.windowHeight;
  m_swapChainDesc.SampleDesc.Count   = m_deviceParams.swapChainSampleCount;
  m_swapChainDesc.SampleDesc.Quality = 0;
  m_swapChainDesc.BufferUsage        = m_deviceParams.swapChainUsage;
  m_swapChainDesc.BufferCount        = m_deviceParams.swapChainBufferCount;
  m_swapChainDesc.SwapEffect         = DXGI_SWAP_EFFECT_FLIP_DISCARD;
  m_swapChainDesc.Flags              = m_deviceParams.allowModeSwitch ? DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH : 0;

  switch (m_deviceParams.swapChainFormat)
  {
  case nvrhi::Format::SRGBA8_UNORM:
    m_swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    break;
  case nvrhi::Format::SBGRA8_UNORM:
    m_swapChainDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    break;
  default:
    m_swapChainDesc.Format = nvrhi::d3d12::convertFormat(m_deviceParams.swapChainFormat);
    break;
  }

  nvrhi::RefCountPtr<IDXGIFactory5> pDxgiFactory5;
  if (SUCCEEDED(m_pFactory->QueryInterface(IID_PPV_ARGS(&pDxgiFactory5))))
  {
    BOOL supported = 0;
    if (SUCCEEDED(pDxgiFactory5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &supported, sizeof(supported))))
      m_tearingSupported = (supported != 0);
  }

  if (m_tearingSupported)
    m_swapChainDesc.Flags |= DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;

  m_fullScreenDesc                         = {};
  m_fullScreenDesc.RefreshRate.Numerator   = m_deviceParams.refreshRate;
  m_fullScreenDesc.RefreshRate.Denominator = 1;
  m_fullScreenDesc.ScanlineOrdering        = DXGI_MODE_SCANLINE_ORDER_PROGRESSIVE;
  m_fullScreenDesc.Scaling                 = DXGI_MODE_SCALING_UNSPECIFIED;
  m_fullScreenDesc.Windowed                = !m_deviceParams.startFullscreen;

  nvrhi::RefCountPtr<IDXGISwapChain1> pSwapChain1;
  m_pFactory->CreateSwapChainForHwnd(m_pGraphicsQueue, m_deviceParams.windowHandle, &m_swapChainDesc, &m_fullScreenDesc, nullptr, &pSwapChain1) >> Check;
  pSwapChain1->QueryInterface(IID_PPV_ARGS(&m_swapChain)) >> Check;

  createRenderTargets();

  m_pDevice->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_frameFence)) >> Check;

  for (UINT bufferIndex = 0; bufferIndex < m_swapChainDesc.BufferCount; bufferIndex++)
    m_frameFenceEvents.push_back(CreateEvent(nullptr, false, true, nullptr));

  logInfo("Created Swap Chain and Events");
}

void dx12::CD3D12DeviceManager::createRenderTargets()
{
  m_swapChainBuffers.resize(m_swapChainDesc.BufferCount);
  m_rhiSwapChainBuffers.resize(m_swapChainDesc.BufferCount);

  for (UINT n = 0; n < m_swapChainDesc.BufferCount; n++)
  {
    m_swapChain->GetBuffer(n, IID_PPV_ARGS(&m_swapChainBuffers[n])) >> Check;

    nvrhi::TextureDesc textureDesc;
    textureDesc.width            = m_deviceParams.windowWidth;
    textureDesc.height           = m_deviceParams.windowHeight;
    textureDesc.sampleCount      = m_deviceParams.swapChainSampleCount;
    textureDesc.sampleQuality    = m_deviceParams.swapChainSampleQuality;
    textureDesc.format           = m_deviceParams.swapChainFormat;
    textureDesc.debugName        = "SwapChainBuffer";
    textureDesc.isRenderTarget   = true;
    textureDesc.isUAV            = false;
    textureDesc.initialState     = nvrhi::ResourceStates::Present;
    textureDesc.keepInitialState = true;

    m_rhiSwapChainBuffers[n] = m_rhiDevice->createHandleForNativeTexture(nvrhi::ObjectTypes::D3D12_Resource, nvrhi::Object(m_swapChainBuffers[n]), textureDesc);
  }

  logInfo("Created Render Targets");
}

void dx12::CD3D12DeviceManager::releaseRenderTargets()
{
  if (m_rhiDevice)
  {
    m_rhiDevice->waitForIdle();
    m_rhiDevice->runGarbageCollection();
  }

  for (auto e : m_frameFenceEvents)
    SetEvent(e);

  m_rhiSwapChainBuffers.clear();
  m_swapChainBuffers.clear();
}
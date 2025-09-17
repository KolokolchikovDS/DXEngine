module;
#include <nvrhi/d3d12.h>
#include <d3d12.h>
#include <dxgi1_6.h>
module Engine.Graphics.RHI.DX12.DeviceManager;
import :CheckError;
import :NativeDeviceBuilder;
import Engine.Foundation.Logger;

dx12::CD3D12DeviceManager::CD3D12DeviceManager(const SDeviceCreationParameters& deviceParams)
  : m_deviceParams(deviceParams)
{
  createNativeDevice(m_pDevice, m_pFactory);
  createNativeCommandQueue();
  nvrhi::d3d12::DeviceDesc deviceDesc;
  deviceDesc.errorCB               = &m_messageCallback;
  deviceDesc.pDevice               = m_pDevice;
  deviceDesc.pGraphicsCommandQueue = m_pGraphicsQueue;
  m_rhiDevice                      = nvrhi::d3d12::createDevice(deviceDesc);
  createSwapChain();
}

dx12::CD3D12DeviceManager::~CD3D12DeviceManager()
{
  destroyDeviceAndSwapChain();
}

nvrhi::IDevice* dx12::CD3D12DeviceManager::getDevice() const
{
  return m_rhiDevice;
}

bool dx12::CD3D12DeviceManager::beginFrame()
{
  DXGI_SWAP_CHAIN_DESC1 newSwapChainDesc;
  DXGI_SWAP_CHAIN_FULLSCREEN_DESC newFullScreenDesc;
  if (SUCCEEDED(m_swapChain->GetDesc1(&newSwapChainDesc)) && SUCCEEDED(m_swapChain->GetFullscreenDesc(&newFullScreenDesc)))
  {
    if (m_fullScreenDesc.Windowed != newFullScreenDesc.Windowed)
    {

      m_fullScreenDesc                = newFullScreenDesc;
      m_swapChainDesc                 = newSwapChainDesc;
      m_deviceParams.backBufferWidth  = newSwapChainDesc.Width;
      m_deviceParams.backBufferHeight = newSwapChainDesc.Height;

      resizeSwapChain();
     // backBufferResized();
    }
  }
  auto bufferIndex = m_swapChain->GetCurrentBackBufferIndex();
  WaitForSingleObject(m_frameFenceEvents[bufferIndex], INFINITE);
  return true;
}

bool dx12::CD3D12DeviceManager::present()
{
  if (!m_bIsWindowVisible)
    return true;

  auto bufferIndex = m_swapChain->GetCurrentBackBufferIndex();

  UINT presentFlags = 0;
  if (!m_deviceParams.vsyncEnabled && m_fullScreenDesc.Windowed && m_tearingSupported)
    presentFlags |= DXGI_PRESENT_ALLOW_TEARING;

  HRESULT result = m_swapChain->Present(m_deviceParams.vsyncEnabled ? 1 : 0, presentFlags);

  m_frameFence->SetEventOnCompletion(m_frameCount, m_frameFenceEvents[bufferIndex]);
  m_pGraphicsQueue->Signal(m_frameFence, m_frameCount);
  m_frameCount++;
  return SUCCEEDED(result);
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

  logInfo("Create Command Queues");
}

void dx12::CD3D12DeviceManager::createSwapChain()
{
  ZeroMemory(&m_swapChainDesc, sizeof(m_swapChainDesc));
  m_swapChainDesc.Width              = m_deviceParams.backBufferWidth;
  m_swapChainDesc.Height             = m_deviceParams.backBufferHeight;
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

  for (int32 i = 0; i < m_swapChainDesc.BufferCount; i++)
  {
    m_swapChain->GetBuffer(i, IID_PPV_ARGS(&m_swapChainBuffers[i])) >> Check;

    nvrhi::TextureDesc textureDesc;
    textureDesc.width            = m_deviceParams.backBufferWidth;
    textureDesc.height           = m_deviceParams.backBufferHeight;
    textureDesc.sampleCount      = m_deviceParams.swapChainSampleCount;
    textureDesc.sampleQuality    = m_deviceParams.swapChainSampleQuality;
    textureDesc.format           = m_deviceParams.swapChainFormat;
    textureDesc.debugName        = "SwapChainBuffer";
    textureDesc.isRenderTarget   = true;
    textureDesc.isUAV            = false;
    textureDesc.initialState     = nvrhi::ResourceStates::Present;
    textureDesc.keepInitialState = true;

    m_rhiSwapChainBuffers[i] = m_rhiDevice->createHandleForNativeTexture(nvrhi::ObjectTypes::D3D12_Resource, nvrhi::Object(m_swapChainBuffers[i]), textureDesc);
  }
  createFrameBuffers();

  logInfo("Created Render Targets");
}

void dx12::CD3D12DeviceManager::createFrameBuffers()
{
  m_swapChainFramebuffers.resize(m_swapChainDesc.BufferCount);
  for (int32 i = 0; i < m_swapChainDesc.BufferCount; i++)
  {
    auto framebufferDesc = nvrhi::FramebufferDesc()
        .addColorAttachment(m_rhiSwapChainBuffers[i]);

    nvrhi::FramebufferHandle framebuffer = m_rhiDevice->createFramebuffer(framebufferDesc);
  }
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

void dx12::CD3D12DeviceManager::destroyDeviceAndSwapChain()
{
  m_rhiSwapChainBuffers.clear();

  releaseRenderTargets();

  m_rhiDevice = nullptr;

  for (auto fenceEvent : m_frameFenceEvents)
  {
    WaitForSingleObject(fenceEvent, INFINITE);
    CloseHandle(fenceEvent);
  }

  m_frameFenceEvents.clear();

  if (m_swapChain)
    m_swapChain->SetFullscreenState(false, nullptr);


  m_swapChainBuffers.clear();

  m_frameFence     = nullptr;
  m_swapChain      = nullptr;
  m_pGraphicsQueue = nullptr;
  m_pDevice        = nullptr;
}

void dx12::CD3D12DeviceManager::resizeSwapChain()
{
  releaseRenderTargets();
  if (!m_rhiDevice)
    return;
  if (!m_swapChain)
    return;

  m_swapChain->ResizeBuffers(
      m_deviceParams.swapChainBufferCount,
      m_deviceParams.backBufferWidth,
      m_deviceParams.backBufferHeight,
      m_swapChainDesc.Format,
      m_swapChainDesc.Flags);

  createRenderTargets();
}

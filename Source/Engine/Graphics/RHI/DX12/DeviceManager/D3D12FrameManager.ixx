module;
#include <d3d12.h>
#include <dxgi1_6.h>
#include <nvrhi/d3d12.h>
export module Engine.Graphics.RHI.DX12.DeviceManager:FrameManager;
import :NativeFactory;
import :NativeDevice;
import :NativeQueue;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;

namespace dx12
{
  export struct SBackBufferParams
  {
    HWND windowHandle;
    int32 backBufferWidth  = 1280;
    int32 backBufferHeight = 780;

    uint32 refreshRate            = 0;
    uint32 swapChainBufferCount   = 3;
    uint32 swapChainSampleCount   = 1;
    uint32 swapChainSampleQuality = 0;

    DXGI_USAGE swapChainUsage     = DXGI_USAGE_SHADER_INPUT | DXGI_USAGE_RENDER_TARGET_OUTPUT;
    nvrhi::Format swapChainFormat = nvrhi::Format::SRGBA8_UNORM;

    bool allowModeSwitch = false;
    bool vsyncEnabled    = false;
    bool startFullscreen = false;
  };


  export class CD3D12FrameManager
  {
  public:
    CD3D12FrameManager(const SBackBufferParams&, nvrhi::IDevice*, CD3D12NativeFactory&, CD3D12NativeDevice&, CD3D12GraphicsQueue&);
    ~CD3D12FrameManager();

    void onWindowSizeChanged(int32 newWidth, int32 newHeight);
    bool beginFrame();
    bool endFrame(CD3D12GraphicsQueue&);

    nvrhi::ICommandList* currentCommandList() { return m_currentCommandList; }
    nvrhi::IFramebuffer* currentFrameBuffer() { return getFramebuffer(getCurrentBackBufferIndex()); }

  private:
    void createSwapChain(CD3D12NativeFactory&, CD3D12NativeDevice&, CD3D12GraphicsQueue&);
    void createRenderTargets();
    void createCommandLists();
    void releaseRenderTargets();
    void destroyDeviceAndSwapChain();
    void resizeSwapChain();
    void createFrameBuffers();
    uint32 getCurrentBackBufferIndex() const;
    nvrhi::IFramebuffer* getFramebuffer(uint32_t index);


    SBackBufferParams m_backBufferParams;
    EventHandler<int32, int32> m_windowsResizedEvent;
    nvrhi::DeviceHandle m_nvrhiDevice;

    nvrhi::RefCountPtr<IDXGISwapChain3> m_swapChain;
    DXGI_SWAP_CHAIN_DESC1 m_swapChainDesc{};
    DXGI_SWAP_CHAIN_FULLSCREEN_DESC m_fullScreenDesc{};
    bool m_tearingSupported = false;

    Vector<nvrhi::RefCountPtr<ID3D12Resource>> m_swapChainBuffers;
    Vector<nvrhi::TextureHandle> m_rhiSwapChainBuffers;
    Vector<nvrhi::FramebufferHandle> m_swapChainFramebuffers;
    int32 m_currentBufferIndex = 0;
    uint64 m_frameCount        = 1;

    nvrhi::RefCountPtr<ID3D12Fence> m_frameFence;
    Vector<HANDLE> m_frameFenceEvents;

    bool m_bIsWindowVisible = true;

    Vector<nvrhi::CommandListHandle> m_commandLists;
    nvrhi::CommandListHandle m_currentCommandList;
  };


  CD3D12FrameManager::CD3D12FrameManager(
      const SBackBufferParams& creationParams,
      nvrhi::IDevice* rhiDevice,
      CD3D12NativeFactory& factory,
      CD3D12NativeDevice& device,
      CD3D12GraphicsQueue& queue)
    : m_backBufferParams{creationParams},
      m_nvrhiDevice{rhiDevice},
      m_windowsResizedEvent{createEventHandler(&getEventStorage().OnMainWindowResized, this, &dx12::CD3D12FrameManager::onWindowSizeChanged)}

  {
    createSwapChain(factory, device, queue);
    createRenderTargets();
    createCommandLists();
    createFrameBuffers();
  }

  CD3D12FrameManager::~CD3D12FrameManager()
  {
    destroyDeviceAndSwapChain();
  }

  void CD3D12FrameManager::onWindowSizeChanged(int32 newWidth, int32 newHeight)
  {
    m_backBufferParams.backBufferWidth  = newWidth;
    m_backBufferParams.backBufferHeight = newHeight;
    resizeSwapChain();
  }

  bool CD3D12FrameManager::beginFrame()
  {
    DXGI_SWAP_CHAIN_DESC1 newSwapChainDesc;
    DXGI_SWAP_CHAIN_FULLSCREEN_DESC newFullScreenDesc;
    if (SUCCEEDED(m_swapChain->GetDesc1(&newSwapChainDesc)) && SUCCEEDED(m_swapChain->GetFullscreenDesc(&newFullScreenDesc)))
    {
      if (m_fullScreenDesc.Windowed != newFullScreenDesc.Windowed)
      {
        m_fullScreenDesc                    = newFullScreenDesc;
        m_swapChainDesc                     = newSwapChainDesc;
        m_backBufferParams.backBufferWidth  = newSwapChainDesc.Width;
        m_backBufferParams.backBufferHeight = newSwapChainDesc.Height;

        resizeSwapChain();
        // backBufferResized();
      }
    }
    m_currentBufferIndex = getCurrentBackBufferIndex();
    WaitForSingleObject(m_frameFenceEvents[m_currentBufferIndex], INFINITE);
    m_currentCommandList = m_commandLists[m_currentBufferIndex];

    return true;
  }

  bool CD3D12FrameManager::endFrame(CD3D12GraphicsQueue& graphicQueue)
  {
    if (!m_bIsWindowVisible)
      return true;

    UINT presentFlags = 0;
    if (!m_backBufferParams.vsyncEnabled && m_fullScreenDesc.Windowed && m_tearingSupported)
      presentFlags |= DXGI_PRESENT_ALLOW_TEARING;

    HRESULT result = m_swapChain->Present(m_backBufferParams.vsyncEnabled ? 1 : 0, presentFlags);

    m_frameFence->SetEventOnCompletion(m_frameCount, m_frameFenceEvents[m_currentBufferIndex]);
    graphicQueue.get()->Signal(m_frameFence, m_frameCount) >> Check;
    m_frameCount++;
    return SUCCEEDED(result);
  }

  void CD3D12FrameManager::createSwapChain(CD3D12NativeFactory& factory, CD3D12NativeDevice& device, CD3D12GraphicsQueue& queue)
  {
    ZeroMemory(&m_swapChainDesc, sizeof(m_swapChainDesc));
    m_swapChainDesc.Width              = m_backBufferParams.backBufferWidth;
    m_swapChainDesc.Height             = m_backBufferParams.backBufferHeight;
    m_swapChainDesc.SampleDesc.Count   = m_backBufferParams.swapChainSampleCount;
    m_swapChainDesc.SampleDesc.Quality = m_backBufferParams.swapChainSampleQuality;
    m_swapChainDesc.BufferUsage        = m_backBufferParams.swapChainUsage;
    m_swapChainDesc.BufferCount        = m_backBufferParams.swapChainBufferCount;
    m_swapChainDesc.SwapEffect         = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    m_swapChainDesc.Flags              = m_backBufferParams.allowModeSwitch ? DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH : 0;
    m_swapChainDesc.Scaling            = DXGI_SCALING_NONE;
    m_swapChainDesc.AlphaMode          = DXGI_ALPHA_MODE_IGNORE;

    switch (m_backBufferParams.swapChainFormat)
    {
    case nvrhi::Format::SRGBA8_UNORM:
      m_swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
      break;
    case nvrhi::Format::SBGRA8_UNORM:
      m_swapChainDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
      break;
    default:
      m_swapChainDesc.Format = nvrhi::d3d12::convertFormat(m_backBufferParams.swapChainFormat);
      break;
    }

    nvrhi::RefCountPtr<IDXGIFactory5> pDxgiFactory5;
    if (SUCCEEDED(factory.get()->QueryInterface(IID_PPV_ARGS(&pDxgiFactory5))))
    {
      BOOL supported = 0;
      if (SUCCEEDED(pDxgiFactory5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &supported, sizeof(supported))))
        m_tearingSupported = (supported != 0);
    }

    if (m_tearingSupported)
      m_swapChainDesc.Flags |= DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;

    m_fullScreenDesc                         = {};
    m_fullScreenDesc.RefreshRate.Numerator   = m_backBufferParams.refreshRate;
    m_fullScreenDesc.RefreshRate.Denominator = 1;
    m_fullScreenDesc.ScanlineOrdering        = DXGI_MODE_SCANLINE_ORDER_PROGRESSIVE;
    m_fullScreenDesc.Scaling                 = DXGI_MODE_SCALING_UNSPECIFIED;
    m_fullScreenDesc.Windowed                = !m_backBufferParams.startFullscreen;

    nvrhi::RefCountPtr<IDXGISwapChain1> pSwapChain1;
    factory.get()->MakeWindowAssociation(m_backBufferParams.windowHandle, DXGI_MWA_NO_ALT_ENTER) >> Check;
    factory.get()->CreateSwapChainForHwnd(queue.get(), m_backBufferParams.windowHandle, &m_swapChainDesc, &m_fullScreenDesc, nullptr, &pSwapChain1) >> Check;
    pSwapChain1->QueryInterface(IID_PPV_ARGS(&m_swapChain)) >> Check;

    device.get()->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_frameFence)) >> Check;

    for (UINT bufferIndex = 0; bufferIndex < m_swapChainDesc.BufferCount; bufferIndex++)
      m_frameFenceEvents.push_back(CreateEvent(nullptr, false, true, nullptr));

    logInfo("Created Swap Chain");
  }

  void CD3D12FrameManager::createRenderTargets()
  {
    m_swapChainBuffers.resize(m_swapChainDesc.BufferCount);
    m_rhiSwapChainBuffers.resize(m_swapChainDesc.BufferCount);

    for (int32 i = 0; i < m_swapChainDesc.BufferCount; i++)
    {
      m_swapChain->GetBuffer(i, IID_PPV_ARGS(&m_swapChainBuffers[i])) >> Check;

      nvrhi::TextureDesc textureDesc;
      textureDesc.width            = m_backBufferParams.backBufferWidth;
      textureDesc.height           = m_backBufferParams.backBufferHeight;
      textureDesc.sampleCount      = m_backBufferParams.swapChainSampleCount;
      textureDesc.sampleQuality    = m_backBufferParams.swapChainSampleQuality;
      textureDesc.format           = m_backBufferParams.swapChainFormat;
      textureDesc.debugName        = "SwapChainBuffer";
      textureDesc.isRenderTarget   = true;
      textureDesc.isUAV            = false;
      textureDesc.initialState     = nvrhi::ResourceStates::Present;
      textureDesc.keepInitialState = true;

      m_rhiSwapChainBuffers[i] = m_nvrhiDevice->createHandleForNativeTexture(
          nvrhi::ObjectTypes::D3D12_Resource,
          nvrhi::Object(m_swapChainBuffers[i]),
          textureDesc);
    }
  }

  void CD3D12FrameManager::createCommandLists()
  {
    m_commandLists.resize(m_swapChainDesc.BufferCount);
    for (int32 i        = 0; i < m_swapChainDesc.BufferCount; i++)
      m_commandLists[i] = m_nvrhiDevice->createCommandList();

    logInfo("Created Frame Buffers & Command Lists");
  }

  void CD3D12FrameManager::releaseRenderTargets()
  {
    if (m_nvrhiDevice)
    {
      m_nvrhiDevice->waitForIdle();
      m_nvrhiDevice->runGarbageCollection();
    }

    for (auto e : m_frameFenceEvents)
      SetEvent(e);

    m_swapChainFramebuffers.clear();
    m_rhiSwapChainBuffers.clear();
    m_swapChainBuffers.clear();
  }

  void CD3D12FrameManager::destroyDeviceAndSwapChain()
  {
    if (m_nvrhiDevice)
    {
      m_nvrhiDevice->waitForIdle();
      m_nvrhiDevice->runGarbageCollection();
    }

    if (m_swapChain)
      m_swapChain->SetFullscreenState(false, nullptr);

    releaseRenderTargets();

    m_currentCommandList = nullptr;
    m_commandLists.clear();

    for (auto fenceEvent : m_frameFenceEvents)
    {
      WaitForSingleObject(fenceEvent, INFINITE);
      CloseHandle(fenceEvent);
    }
    m_frameFenceEvents.clear();
    m_frameFence  = nullptr;
    m_nvrhiDevice = nullptr;
    m_swapChain   = nullptr;
  }

  void CD3D12FrameManager::resizeSwapChain()
  {
    releaseRenderTargets();
    if (!m_swapChain)
      return;

    m_swapChain->ResizeBuffers(
        m_backBufferParams.swapChainBufferCount,
        m_backBufferParams.backBufferWidth,
        m_backBufferParams.backBufferHeight,
        m_swapChainDesc.Format,
        m_swapChainDesc.Flags);

    createRenderTargets();
    createFrameBuffers();
    logInfo("Resize Swap Chain");
  }

  void CD3D12FrameManager::createFrameBuffers()
  {
    m_swapChainFramebuffers.resize(m_swapChainDesc.BufferCount);
    for (int32 i = 0; i < m_swapChainDesc.BufferCount; i++)
    {
      auto framebufferDesc       = nvrhi::FramebufferDesc().addColorAttachment(m_rhiSwapChainBuffers[i]);
      m_swapChainFramebuffers[i] = m_nvrhiDevice->createFramebuffer(framebufferDesc);
    }
  }

  uint32 CD3D12FrameManager::getCurrentBackBufferIndex() const
  {
    return m_swapChain->GetCurrentBackBufferIndex();
  }

  nvrhi::IFramebuffer* CD3D12FrameManager::getFramebuffer(uint32_t index)
  {
    if (index < m_swapChainFramebuffers.size())
      return m_swapChainFramebuffers[index];
    return nullptr;
  }
}
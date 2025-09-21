module;
#include <d3d12.h>
#include <dxgi1_6.h>
#include <nvrhi/d3d12.h>
export module Engine.Graphics.RHI.DX12.DeviceManager:FrameManager;
import :NativeFactory;
import :NativeDevice;
import :NativeQueue;
import :CreationParameters;
import :CheckError;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;
import Engine.Foundation.Logger;
import <mutex>;
import <atomic>;

namespace dx12
{
  export class CD3D12FrameManager
  {
    struct SFrameContext
    {
      HANDLE fenceEvent = nullptr;
      uint64 fenceValue = 0;
      nvrhi::CommandListHandle commandList{};
      nvrhi::RefCountPtr<ID3D12Resource> swapChainBackbuffer{};
      nvrhi::TextureHandle backbufferTexture{};
      nvrhi::FramebufferHandle framebuffer{};
    };

  public:
    CD3D12FrameManager(const SBackBufferParams&, nvrhi::IDevice*, CD3D12NativeFactory&, CD3D12NativeDevice&, CD3D12GraphicsQueue&);
    ~CD3D12FrameManager();

    void onWindowSizeChanged(int32 width, int32 height);
    bool beginFrame();
    bool endFrame(CD3D12GraphicsQueue&);

    nvrhi::ICommandList* currentCommandList()
    {
      return currentFrameContext().commandList;
    }

    nvrhi::IFramebuffer* currentFrameBuffer() const
    {
      return getFramebuffer(m_currentBufferIndex);
    }

    SFrameContext& currentFrameContext()
    {
      return m_frameContexts[m_currentBufferIndex];
    }

    uint32 currentBackBufferIndex() const
    {
      return m_swapChain->GetCurrentBackBufferIndex();
    }

  private:
    void createSwapChain(CD3D12NativeFactory&, CD3D12NativeDevice&, CD3D12GraphicsQueue&);
    void createRenderTargets();
    void createFrameBuffers();
    void createCommandLists();

    void releaseRenderTargets();
    void destroyFrameResources();
    void resizeSwapChain();

    nvrhi::IFramebuffer* getFramebuffer(uint32 index) const;


    SBackBufferParams m_backBufferParams;
    EventHandler<int32, int32> m_windowsResizedEvent;
    nvrhi::DeviceHandle m_nvrhiDevice;

    nvrhi::RefCountPtr<IDXGISwapChain3> m_swapChain;
    DXGI_SWAP_CHAIN_DESC1 m_swapChainDesc;
    Vector<SFrameContext> m_frameContexts;

    uint64 m_frameCount              = 1;
    int32 m_currentBufferIndex       = 0;
    bool m_tearingSupported          = false;
    bool m_isWindowVisible           = true;
    std::atomic<bool> m_isNeedResize = false;

    nvrhi::RefCountPtr<ID3D12Fence> m_frameFence;

    nvrhi::TextureHandle m_depthTexture;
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
    m_frameContexts.resize(m_backBufferParams.swapChainBufferCount);
    createSwapChain(factory, device, queue);
    createRenderTargets();
    createFrameBuffers();
    createCommandLists();
  }

  CD3D12FrameManager::~CD3D12FrameManager()
  {
    destroyFrameResources();
  }

  void CD3D12FrameManager::onWindowSizeChanged(int32 width, int32 height)
  {
    if (width <= 50 || height <= 50)
      return;
    if (width == m_backBufferParams.backBufferWidth && height == m_backBufferParams.backBufferHeight)
      return;

    m_backBufferParams.backBufferWidth  = width;
    m_backBufferParams.backBufferHeight = height;
    m_isNeedResize.store(true, std::memory_order_relaxed);
  }

  bool CD3D12FrameManager::beginFrame()
  {
    m_currentBufferIndex = currentBackBufferIndex();

    if (auto& frame = m_frameContexts[m_currentBufferIndex]; frame.fenceValue != 0)
      if (m_frameFence->GetCompletedValue() < frame.fenceValue)
      {
        m_frameFence->SetEventOnCompletion(frame.fenceValue, frame.fenceEvent) >> Check;
        WaitForSingleObject(frame.fenceEvent, INFINITE);
      }

    return true;
  }

  bool CD3D12FrameManager::endFrame(CD3D12GraphicsQueue& graphicQueue)
  {
    const uint32 prevIndex = m_currentBufferIndex;

    UINT presentFlags = 0;
    if (!m_backBufferParams.vsyncEnabled && m_tearingSupported)
      presentFlags |= DXGI_PRESENT_ALLOW_TEARING;

    const HRESULT hr = m_swapChain->Present(m_backBufferParams.vsyncEnabled ? 1 : 0, presentFlags);

    if (hr == DXGI_STATUS_OCCLUDED)
      return false;
    else if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET)
      return false;
    else if (FAILED(hr))
      return false;

    const uint64 signalValue = ++m_frameCount;
    graphicQueue.get()->Signal(m_frameFence, signalValue) >> Check;
    m_frameContexts[prevIndex].fenceValue = signalValue;

    if (m_isNeedResize.exchange(false))
    {
      if (m_frameFence->GetCompletedValue() < signalValue)
      {
        HANDLE evt = m_frameContexts[prevIndex].fenceEvent;
        m_frameFence->SetEventOnCompletion(signalValue, evt) >> Check;
        WaitForSingleObject(evt, INFINITE);
      }
      resizeSwapChain();
    }

    return true;
  }

  void CD3D12FrameManager::createSwapChain(CD3D12NativeFactory& factory, CD3D12NativeDevice& device, CD3D12GraphicsQueue& queue)
  {
    ZeroMemory(&m_swapChainDesc, sizeof(m_swapChainDesc));
    m_swapChainDesc.Width              = m_backBufferParams.backBufferWidth;
    m_swapChainDesc.Height             = m_backBufferParams.backBufferHeight;
    m_swapChainDesc.SampleDesc.Count   = 1;
    m_swapChainDesc.SampleDesc.Quality = 0;
    m_swapChainDesc.BufferUsage        = m_backBufferParams.swapChainUsage;
    m_swapChainDesc.BufferCount        = m_backBufferParams.swapChainBufferCount;
    m_swapChainDesc.SwapEffect         = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    m_swapChainDesc.Flags              = 0;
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

    nvrhi::RefCountPtr<IDXGISwapChain1> pSwapChain1;
    factory.get()->MakeWindowAssociation(m_backBufferParams.windowHandle, DXGI_MWA_NO_ALT_ENTER) >> Check;
    factory.get()->CreateSwapChainForHwnd(queue.get(), m_backBufferParams.windowHandle, &m_swapChainDesc, nullptr, nullptr, &pSwapChain1) >> Check;
    pSwapChain1->QueryInterface(IID_PPV_ARGS(&m_swapChain)) >> Check;

    device.get()->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_frameFence)) >> Check;

    for (int32 bufferIndex                    = 0; bufferIndex < m_backBufferParams.swapChainBufferCount; bufferIndex++)
      m_frameContexts[bufferIndex].fenceEvent = CreateEvent(nullptr, false, false, nullptr);

    logInfo("Created Swap Chain");
  }

  void CD3D12FrameManager::createRenderTargets()
  {
    if (m_frameContexts.size() != m_backBufferParams.swapChainBufferCount)
      m_frameContexts.resize(m_backBufferParams.swapChainBufferCount);

    for (int32 i = 0; i < m_backBufferParams.swapChainBufferCount; i++)
    {
      m_swapChain->GetBuffer(i, IID_PPV_ARGS(&m_frameContexts[i].swapChainBackbuffer)) >> Check;

      assert(m_frameContexts[i].swapChainBackbuffer != nullptr);

      nvrhi::TextureDesc textureDesc;
      textureDesc.width            = m_backBufferParams.backBufferWidth;
      textureDesc.height           = m_backBufferParams.backBufferHeight;
      textureDesc.sampleCount      = 1;
      textureDesc.sampleQuality    = 0;
      textureDesc.format           = m_backBufferParams.swapChainFormat;
      textureDesc.debugName        = "SwapChainBuffer";
      textureDesc.isRenderTarget   = true;
      textureDesc.isUAV            = false;
      textureDesc.initialState     = nvrhi::ResourceStates::Present;
      textureDesc.keepInitialState = true;

      m_frameContexts[i].backbufferTexture =
          m_nvrhiDevice->createHandleForNativeTexture(nvrhi::ObjectTypes::D3D12_Resource, nvrhi::Object(m_frameContexts[i].swapChainBackbuffer), textureDesc);

      assert(m_frameContexts[i].backbufferTexture != nullptr);
    }

    {
      nvrhi::TextureDesc depthDesc;
      depthDesc.width            = m_backBufferParams.backBufferWidth;
      depthDesc.height           = m_backBufferParams.backBufferHeight;
      depthDesc.sampleCount      = 1;
      depthDesc.format           = nvrhi::Format::D24S8;
      depthDesc.debugName        = "DepthStencilBuffer";
      depthDesc.isRenderTarget   = true;
      depthDesc.isUAV            = false;
      depthDesc.clearValue       = nvrhi::Color(1.f);
      depthDesc.initialState     = nvrhi::ResourceStates::DepthWrite;
      depthDesc.keepInitialState = true;

      m_depthTexture = m_nvrhiDevice->createTexture(depthDesc);

      assert(m_depthTexture != nullptr);
    }

    logInfo("Created Render Targets");
  }

  void CD3D12FrameManager::createFrameBuffers()
  {
    for (int32 i = 0; i < m_swapChainDesc.BufferCount; i++)
    {
      auto framebufferDesc = nvrhi::FramebufferDesc().addColorAttachment(m_frameContexts[i].backbufferTexture)
                                                     .setDepthAttachment(m_depthTexture);
      
      m_frameContexts[i].framebuffer = m_nvrhiDevice->createFramebuffer(framebufferDesc);
      assert(m_frameContexts[i].framebuffer != nullptr);
    }
    logInfo("Created FrameBuffers");
  }

  void CD3D12FrameManager::createCommandLists()
  {
    for (int32 i                     = 0; i < m_swapChainDesc.BufferCount; i++)
      m_frameContexts[i].commandList = m_nvrhiDevice->createCommandList();
    logInfo("Created Command Lists");
  }

  void CD3D12FrameManager::releaseRenderTargets()
  {
    for (auto& fc : m_frameContexts)
    {
      fc.framebuffer         = nullptr;
      fc.backbufferTexture   = nullptr;
      fc.swapChainBackbuffer = nullptr;
      fc.fenceValue          = 0;
    }
    m_depthTexture = nullptr;

    if (m_nvrhiDevice)
    {
      m_nvrhiDevice->waitForIdle();
      m_nvrhiDevice->runGarbageCollection();
    }
  }

  void CD3D12FrameManager::destroyFrameResources()
  {
    releaseRenderTargets();

    for (auto& fc : m_frameContexts)
    {
      if (fc.fenceEvent && fc.fenceValue != 0 && m_frameFence && m_frameFence->GetCompletedValue() < fc.fenceValue)
      {
        m_frameFence->SetEventOnCompletion(fc.fenceValue, fc.fenceEvent) >> Check;
        WaitForSingleObject(fc.fenceEvent, INFINITE);
      }
      CloseHandle(fc.fenceEvent);
      fc.fenceEvent = nullptr;
    }

    for (auto& fc : m_frameContexts)
      fc.commandList = nullptr;

    m_frameFence  = nullptr;
    m_nvrhiDevice = nullptr;
    m_swapChain   = nullptr;

    m_frameContexts.clear();
  }

  void CD3D12FrameManager::resizeSwapChain()
  {
    releaseRenderTargets();

    if (!m_swapChain)
      return;

    HRESULT hr = m_swapChain->ResizeBuffers(
        m_backBufferParams.swapChainBufferCount,
        m_backBufferParams.backBufferWidth,
        m_backBufferParams.backBufferHeight,
        m_swapChainDesc.Format,
        m_swapChainDesc.Flags);

    if (FAILED(hr))
    {
      if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET)
      {
        logFatal("Failed to resize swap chain, DEVICE_REMOVED or DEVICE_RESET");
        return;
      }
      logFatal("Failed to resize swap chain");
      return;
    }

    DXGI_SWAP_CHAIN_DESC1 desc1{};
    m_swapChain->GetDesc1(&desc1) >> Check;
    m_swapChainDesc = desc1;

    createRenderTargets();
    createFrameBuffers();

    logInfo("Resize Swap Chain Completed");
  }

  nvrhi::IFramebuffer* CD3D12FrameManager::getFramebuffer(uint32 index) const
  {
    if (index < m_frameContexts.size())
      return m_frameContexts[index].framebuffer.Get();
    return nullptr;
  }
}
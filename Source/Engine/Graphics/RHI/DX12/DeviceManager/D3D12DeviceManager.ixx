module;
#include <dxgi1_6.h>
#include <nvrhi/d3d12.h>
export module Engine.Graphics.RHI.DX12.DeviceManager;
import Engine.Foundation.CoreTypes;
import :MessageCallback;
import Engine.Foundation.EventSystem;

namespace dx12
{
  export struct SDeviceCreationParameters
  {
    HWND windowHandle;
    int32 backBufferWidth           = 1280;
    int32 backBufferHeight          = 780;
    uint32_t refreshRate            = 0;
    uint32_t swapChainBufferCount   = 3;
    uint32_t swapChainSampleCount   = 1;
    uint32_t swapChainSampleQuality = 0;
    uint32_t maxFramesInFlight      = 2;
    DXGI_USAGE swapChainUsage       = DXGI_USAGE_SHADER_INPUT | DXGI_USAGE_RENDER_TARGET_OUTPUT;
    D3D_FEATURE_LEVEL featureLevel  = D3D_FEATURE_LEVEL_11_1;
    nvrhi::Format swapChainFormat   = nvrhi::Format::SRGBA8_UNORM;
    bool enableDebugRuntime         = false;
    bool enableWarningsAsErrors     = false;
    bool enableGPUValidation        = false;
    bool enableHeapDirectlyIndexed  = false;
    bool allowModeSwitch            = false;
    bool vsyncEnabled               = false;
    bool startFullscreen            = false;
  };


  export class CD3D12DeviceManager
  {
  public:
    explicit CD3D12DeviceManager(const SDeviceCreationParameters& deviceParams);
    ~CD3D12DeviceManager();

    nvrhi::IDevice* getDevice() const;

    bool beginFrame();
    bool render();
    bool present();

    void onWindowSizeChanged(int32 newWidth, int32 newHeight);

  private:
    void createNativeCommandQueue();
    void createNvrhiDevice();
    void createSwapChain();
    void createRenderTargets();
    void createCommandLists();
    void releaseRenderTargets();
    void destroyDeviceAndSwapChain();
    void resizeSwapChain();
    void createFrameBuffers();

    uint32 getCurrentBackBufferIndex();
    nvrhi::IFramebuffer* getFramebuffer(uint32_t index);
    nvrhi::IFramebuffer* getCurrentFramebuffer();


    nvrhi::RefCountPtr<ID3D12Device4> m_pDevice;
    nvrhi::RefCountPtr<IDXGIFactory4> m_pFactory;
    nvrhi::DeviceHandle m_rhiDevice;
    SDeviceCreationParameters m_deviceParams;

    nvrhi::RefCountPtr<ID3D12CommandQueue> m_pGraphicsQueue;

    CD3D12MessageCallBack m_messageCallback{};

    nvrhi::RefCountPtr<IDXGISwapChain3> m_swapChain;
    DXGI_SWAP_CHAIN_DESC1 m_swapChainDesc{};
    DXGI_SWAP_CHAIN_FULLSCREEN_DESC m_fullScreenDesc{};
    bool m_tearingSupported = false;
    EventHandler<int32, int32> m_windowsResizedEvent; 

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
}
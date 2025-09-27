module;
#include <d3d12.h>
#include <dxgi1_6.h>
#include <nvrhi/d3d12.h>
export module Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.NativeFactory;
import Engine.Graphics.RHI.DX12.NativeDevice;
import Engine.Graphics.RHI.DX12.NativeQueue;
import Engine.Graphics.RHI.DX12.CreationParameters;
import Engine.Graphics.RHI.DX12.CheckError;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EventSystem;
import Engine.Foundation.Logger;
import <atomic>;

namespace dx12
{
  export class CD3D12FrameManager
  {
    struct SFrameContext
    {
      HANDLE fenceEvent = nullptr;
      uint64 fenceValue = 0;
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

    nvrhi::IFramebuffer* currentFrameBuffer() { return getFramebuffer(m_currentBufferIndex); }
    const nvrhi::IFramebuffer* currentFrameBuffer() const { return getFramebuffer(m_currentBufferIndex); }

    uint32 currentBackBufferIndex() const { return m_currentBufferIndex; }

  private:
    void createSwapChain(CD3D12NativeFactory&, CD3D12NativeDevice&, CD3D12GraphicsQueue&);
    void createRenderTargets();
    void createFrameBuffers();

    void releaseRenderTargets();
    void destroyFrameResources();
    void resizeSwapChain();

    nvrhi::IFramebuffer* getFramebuffer(uint32 index) const;
    
    SBackBufferParams m_backBufferParams;
    EventHandler<int32, int32> m_windowsResizedEvent;
    nvrhi::DeviceHandle m_nvrhiDevice;

    nvrhi::RefCountPtr<IDXGISwapChain3> m_swapChain;
    DXGI_SWAP_CHAIN_DESC1 m_swapChainDesc;
    FVector<SFrameContext> m_frameContexts;
    nvrhi::TextureHandle m_depthTexture;
    
    uint64 m_frameCount              = 1;
    int32 m_currentBufferIndex       = 0;
    bool m_tearingSupported          = false;
    bool m_isWindowVisible           = true;
    
    std::atomic<bool> m_isNeedResize = false;

    nvrhi::RefCountPtr<ID3D12Fence> m_frameFence;
    
  };
}
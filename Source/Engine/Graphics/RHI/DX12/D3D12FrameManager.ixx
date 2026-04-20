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
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Constants;
import Engine.Foundation.Logger;

import <atomic>;

namespace dx12
{
  struct SFrameContext
  {
    HANDLE fenceEvent = nullptr;
    uint64 fenceValue = 0;
    nvrhi::RefCountPtr<ID3D12Resource> swapChainBackbuffer{};
    nvrhi::TextureHandle backbufferTexture{};
    nvrhi::TextureHandle depthTexture;
    nvrhi::FramebufferHandle framebuffer{};
  };

  
  export class CD3D12FrameManager
  {

  public:
    CD3D12FrameManager(const SBackBufferParams&, nvrhi::DeviceHandle, CD3D12NativeFactory&, CD3D12NativeDevice&, CD3D12GraphicsQueue&);
    ~CD3D12FrameManager();

    void resize(int32 width, int32 height);

    size_t beginFrame();

    bool endFrame(CD3D12GraphicsQueue&);

    nvrhi::IFramebuffer& currentFrameBuffer() { return framebuffer(m_currentBufferIndex); }
    const nvrhi::IFramebuffer& currentFrameBuffer() const { return framebuffer(m_currentBufferIndex); }

    const nvrhi::FramebufferInfoEx& framebufferInfo() const { return currentFrameBuffer().getFramebufferInfo(); }

    core::SWindowDimensions currentFrameBufferDimensions() const
    {
      const auto& info = framebufferInfo();
      core::SWindowDimensions res{.width = static_cast<int32>(info.width), .height = static_cast<int32>(info.height)};
      return res;
    }

    size_t currentBackBufferIndex() const { return m_currentBufferIndex; }

  private:
    void createSwapChain(CD3D12NativeFactory&, CD3D12NativeDevice&, CD3D12GraphicsQueue&);
    void createRenderTargets();
    void createFrameBuffers();

    void releaseRenderTargets();
    void destroyFrameResources();
    void resizeSwapChain();

    nvrhi::IFramebuffer& framebuffer(size_t index) const;
    SFrameContext& currentFrameContext();
    SFrameContext& frameContext(size_t index);


    SBackBufferParams m_backBufferParams;
    nvrhi::DeviceHandle m_nvrhiDevice;
    nvrhi::RefCountPtr<IDXGISwapChain3> m_swapChain;
    DXGI_SWAP_CHAIN_DESC1 m_swapChainDesc;
    FArray<SFrameContext, core::c_numFlyFrames> m_frameContexts;
    
    uint64 m_frameCount       = 1;
    size_t m_currentBufferIndex = 0;
    bool m_tearingSupported   = false;
    bool m_isWindowVisible    = true;

    std::atomic<bool> m_isNeedResize = false;

    nvrhi::RefCountPtr<ID3D12Fence> m_fence;
  };
}
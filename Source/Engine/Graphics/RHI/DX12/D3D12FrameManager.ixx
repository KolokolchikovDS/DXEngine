module;
#include <d3d12.h>
#include <dxgi1_6.h>
#include <nvrhi/d3d12.h>
#include <atomic>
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


namespace dx12
{
  struct FrameContext
  {
    HANDLE fenceEvent = nullptr;
    uint64 fenceValue = 0;
    nvrhi::RefCountPtr<ID3D12Resource> swapChainBackbuffer{};
    nvrhi::TextureHandle backbufferTexture{};
    nvrhi::TextureHandle upscaledColorTexture;
    nvrhi::TextureHandle displayDepthTexture;
    nvrhi::TextureHandle sceneColorTexture;
    nvrhi::TextureHandle sceneMotionVectorsTexture;
    nvrhi::TextureHandle sceneNormalsTexture; // view-space normals for SSAO (packed xyz * 0.5 + 0.5)
    nvrhi::TextureHandle depthTexture;
    // Surface inputs the deferred shading pass evaluates the material from: both texture coordinate
    // sets, the world normal and tangent (octahedral), and the material index with its flags.
    nvrhi::TextureHandle gBufferTextures[3];
    // The guides the upscaler denoises the ray traced lighting with (DLSS ray reconstruction),
    // written by the deferred shading pass next to the scene color: the diffuse reflectance, the
    // specular reflectance and the shading normal with the roughness in its alpha channel.
    nvrhi::TextureHandle guideTextures[3];
    nvrhi::FramebufferHandle framebuffer{};
    nvrhi::FramebufferHandle sceneFramebuffer{};
    nvrhi::FramebufferHandle sceneGBufferFramebuffer{};
    // What the deferred shading pass writes: the lit scene color and the view space normals the
    // upscaler guides on. No depth: the pass reads the scene depth instead of testing against it.
    nvrhi::FramebufferHandle sceneShadingFramebuffer{};
  };

  
  export class CD3D12FrameManager
  {

  public:
    CD3D12FrameManager(const BackBufferParams&, nvrhi::DeviceHandle, CD3D12NativeFactory&, CD3D12NativeDevice&, CD3D12GraphicsQueue&);
    ~CD3D12FrameManager();

    void resize(int32 width, int32 height);
    void setRenderSize(int32 width, int32 height);

    size_t beginFrame();

    bool endFrame(CD3D12GraphicsQueue&);

    nvrhi::IFramebuffer& currentFrameBuffer() { return framebuffer(m_currentBufferIndex); }
    const nvrhi::IFramebuffer& currentFrameBuffer() const { return framebuffer(m_currentBufferIndex); }

    nvrhi::IFramebuffer& currentSceneFrameBuffer() { return sceneFramebuffer(m_currentBufferIndex); }
    const nvrhi::IFramebuffer& currentSceneFrameBuffer() const { return sceneFramebuffer(m_currentBufferIndex); }

    const nvrhi::FramebufferInfoEx& framebufferInfo() const { return currentFrameBuffer().getFramebufferInfo(); }

    const nvrhi::FramebufferInfoEx& sceneFramebufferInfo() const { return currentSceneFrameBuffer().getFramebufferInfo(); }

    // The G-buffer framebuffer carries the same depth as the scene one (the geometry pass writes one
    // depth for both paths) plus the motion vectors and the three surface targets.
    nvrhi::IFramebuffer& currentSceneGBufferFrameBuffer() { return sceneGBufferFramebuffer(m_currentBufferIndex); }
    const nvrhi::IFramebuffer& currentSceneGBufferFrameBuffer() const { return sceneGBufferFramebuffer(m_currentBufferIndex); }

    const nvrhi::FramebufferInfoEx& sceneGBufferFramebufferInfo() const { return currentSceneGBufferFrameBuffer().getFramebufferInfo(); }

    nvrhi::IFramebuffer& currentSceneShadingFrameBuffer() { return sceneShadingFramebuffer(m_currentBufferIndex); }
    const nvrhi::IFramebuffer& currentSceneShadingFrameBuffer() const { return sceneShadingFramebuffer(m_currentBufferIndex); }

    const nvrhi::FramebufferInfoEx& sceneShadingFramebufferInfo() const { return currentSceneShadingFrameBuffer().getFramebufferInfo(); }

    int32 displayWidth() const { return m_backBufferParams.backBufferWidth; }
    int32 displayHeight() const { return m_backBufferParams.backBufferHeight; }
    int32 renderWidth() const { return m_renderWidth; }
    int32 renderHeight() const { return m_renderHeight; }

    core::WindowDimensions currentFrameBufferDimensions() const
    {
      const auto& info = framebufferInfo();
      core::WindowDimensions res{.width = static_cast<int32>(info.width), .height = static_cast<int32>(info.height)};
      return res;
    }

    size_t currentBackBufferIndex() const { return m_currentBufferIndex; }

    nvrhi::TextureHandle depthTexture(size_t idx) const { return m_frameContexts[idx].depthTexture; }
    nvrhi::TextureHandle sceneColorTexture(size_t idx) const { return m_frameContexts[idx].sceneColorTexture; }
    nvrhi::TextureHandle sceneMotionVectorsTexture(size_t idx) const { return m_frameContexts[idx].sceneMotionVectorsTexture; }
    nvrhi::TextureHandle sceneNormalsTexture(size_t idx) const { return m_frameContexts[idx].sceneNormalsTexture; }
    nvrhi::TextureHandle upscaledColorTexture(size_t idx) const { return m_frameContexts[idx].upscaledColorTexture; }
    nvrhi::TextureHandle gBufferTexture(size_t idx, size_t index) const { return m_frameContexts[idx].gBufferTextures[index]; }
    // Guides of the upscaler's denoise step, in the order the shading pass writes them: diffuse
    // reflectance, specular reflectance, shading normal with the roughness in alpha.
    nvrhi::TextureHandle guideTexture(size_t idx, size_t index) const { return m_frameContexts[idx].guideTextures[index]; }

  private:
    void createSwapChain(CD3D12NativeFactory&, CD3D12NativeDevice&, CD3D12GraphicsQueue&);
    void createRenderTargets();
    void createFrameBuffers();
    void recreateRenderTargets();

    void releaseRenderTargets();
    void destroyFrameResources();
    void resizeSwapChain();

    nvrhi::IFramebuffer& framebuffer(size_t index) const;
    nvrhi::IFramebuffer& sceneFramebuffer(size_t index) const;
    nvrhi::IFramebuffer& sceneGBufferFramebuffer(size_t index) const;
    nvrhi::IFramebuffer& sceneShadingFramebuffer(size_t index) const;
    FrameContext& currentFrameContext();
    FrameContext& frameContext(size_t index);


    BackBufferParams m_backBufferParams;
    nvrhi::DeviceHandle m_nvrhiDevice;
    nvrhi::RefCountPtr<IDXGISwapChain3> m_swapChain;
    DXGI_SWAP_CHAIN_DESC1 m_swapChainDesc;
    FArray<FrameContext, core::c_numFlyFrames> m_frameContexts;
    
    uint64 m_frameCount       = 1;
    size_t m_currentBufferIndex = 0;
    int32 m_renderWidth       = 0;
    int32 m_renderHeight      = 0;
    bool m_tearingSupported   = false;
    bool m_isWindowVisible    = true;

    std::atomic<bool> m_isNeedResize = false;
    std::atomic<bool> m_isNeedRenderSizeChange = false;

    nvrhi::RefCountPtr<ID3D12Fence> m_fence;
  };
}
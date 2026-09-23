module;
#include <d3d12.h>
#include <dxgi1_6.h>
#include <nvrhi/d3d12.h>
#include <Core/CheckMacros.h>
module Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.NativeFactory;
import Engine.Graphics.RHI.DX12.NativeDevice;
import Engine.Graphics.RHI.DX12.NativeQueue;
import Engine.Graphics.RHI.DX12.CreationParameters;
import Engine.Graphics.RHI.DX12.CheckError;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import Engine.Foundation.CpuProfiler;


using namespace dx12;

namespace
{
  void waitForFrame(const FrameContext& fc, nvrhi::RefCountPtr<ID3D12Fence> fence)
  {
    if (fc.fenceValue != 0)
      if (fence->GetCompletedValue() < fc.fenceValue)
      {
        fence->SetEventOnCompletion(fc.fenceValue, fc.fenceEvent) >> Check;
        WaitForSingleObject(fc.fenceEvent, INFINITE);
      }
  }
}

CD3D12FrameManager::CD3D12FrameManager(
    const BackBufferParams& creationParams,
    nvrhi::DeviceHandle rhiDevice,
    CD3D12NativeFactory& factory,
    CD3D12NativeDevice& device,
    CD3D12GraphicsQueue& queue)
  : m_backBufferParams{creationParams},
    m_nvrhiDevice{rhiDevice},
    m_renderWidth{creationParams.backBufferWidth},
    m_renderHeight{creationParams.backBufferHeight}
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  createSwapChain(factory, device, queue);
  createRenderTargets();
  createFrameBuffers();
}

CD3D12FrameManager::~CD3D12FrameManager()
{
  destroyFrameResources();
}

void CD3D12FrameManager::resize(int32 width, int32 height)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  if (width <= 50 || height <= 50)
    return;
  if (width == m_backBufferParams.backBufferWidth && height == m_backBufferParams.backBufferHeight)
    return;

  m_backBufferParams.backBufferWidth  = width;
  m_backBufferParams.backBufferHeight = height;
  m_isNeedResize.store(true, std::memory_order_relaxed);
}

void CD3D12FrameManager::setRenderSize(int32 width, int32 height)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  if (width <= 0 || height <= 0)
    return;
  if (width == m_renderWidth && height == m_renderHeight)
    return;

  m_renderWidth  = width;
  m_renderHeight = height;
  m_isNeedRenderSizeChange.store(true, std::memory_order_relaxed);
}

size_t CD3D12FrameManager::beginFrame()
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  if (m_isNeedRenderSizeChange.exchange(false))
  {
    waitForFrame(currentFrameContext(), m_fence);
    recreateRenderTargets();
  }

  if (m_isNeedResize.exchange(false))
  {
    waitForFrame(currentFrameContext(), m_fence);
    resizeSwapChain();
  }

  m_currentBufferIndex = static_cast<size_t>(m_swapChain->GetCurrentBackBufferIndex());
  waitForFrame(currentFrameContext(), m_fence);
  return m_currentBufferIndex;
}

bool CD3D12FrameManager::endFrame(CD3D12GraphicsQueue& graphicQueue)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  UINT presentFlags = 0;
  if (!m_backBufferParams.vsyncEnabled && m_tearingSupported)
    presentFlags |= DXGI_PRESENT_ALLOW_TEARING;

  m_swapChain->Present(m_backBufferParams.vsyncEnabled ? 1 : 0, presentFlags);

  const uint64 signalValue = ++m_frameCount;
  graphicQueue.get()->Signal(m_fence, signalValue) >> Check;
  currentFrameContext().fenceValue = signalValue;

  m_nvrhiDevice->runGarbageCollection();
  return true;
}

void CD3D12FrameManager::createSwapChain(CD3D12NativeFactory& factory, CD3D12NativeDevice& device, CD3D12GraphicsQueue& queue)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  ZeroMemory(&m_swapChainDesc, sizeof(m_swapChainDesc));
  m_swapChainDesc.Width              = static_cast<uint32>(m_backBufferParams.backBufferWidth);
  m_swapChainDesc.Height             = static_cast<uint32>(m_backBufferParams.backBufferHeight);
  m_swapChainDesc.SampleDesc.Count   = 1;
  m_swapChainDesc.SampleDesc.Quality = 0;
  m_swapChainDesc.BufferUsage        = m_backBufferParams.swapChainUsage;
  m_swapChainDesc.BufferCount        = static_cast<uint32>(m_backBufferParams.swapChainBufferCount);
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
  factory.get()->CreateSwapChainForHwnd(
      queue.get(),
      m_backBufferParams.windowHandle,
      &m_swapChainDesc,
      nullptr,
      nullptr,
      &pSwapChain1) >> Check;
  pSwapChain1->QueryInterface(IID_PPV_ARGS(&m_swapChain)) >> Check;

  device.get()->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_fence)) >> Check;

  for (size_t bufferIndex                   = 0; bufferIndex < m_backBufferParams.swapChainBufferCount; bufferIndex++)
    m_frameContexts[bufferIndex].fenceEvent = CreateEvent(nullptr, false, false, nullptr);

  nvrhi::RefCountPtr<IDXGIFactory> pParentFactory;
  if (SUCCEEDED(m_swapChain->GetParent(IID_PPV_ARGS(&pParentFactory))))
  {
    pParentFactory->MakeWindowAssociation(m_backBufferParams.windowHandle, DXGI_MWA_NO_ALT_ENTER);
  }

  logInfo("Created Swap Chain");
}

void CD3D12FrameManager::createRenderTargets()
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  const uint32 displayWidth  = static_cast<uint32>(m_backBufferParams.backBufferWidth);
  const uint32 displayHeight = static_cast<uint32>(m_backBufferParams.backBufferHeight);
  const uint32 sceneWidth    = static_cast<uint32>(m_renderWidth);
  const uint32 sceneHeight   = static_cast<uint32>(m_renderHeight);

  for (size_t idx = 0; idx < m_backBufferParams.swapChainBufferCount; idx++)
  {
    m_swapChain->GetBuffer(static_cast<uint32>(idx), IID_PPV_ARGS(&m_frameContexts[idx].swapChainBackbuffer)) >> Check;

    assert(m_frameContexts[idx].swapChainBackbuffer != nullptr);

    nvrhi::TextureDesc textureDesc;
    textureDesc.width            = displayWidth;
    textureDesc.height           = displayHeight;
    textureDesc.sampleCount      = 1;
    textureDesc.sampleQuality    = 0;
    textureDesc.format           = m_backBufferParams.swapChainFormat;
    textureDesc.debugName        = "SwapChainBuffer";
    textureDesc.isRenderTarget   = true;
    textureDesc.isUAV            = false;
    textureDesc.clearValue       = nvrhi::Color(1.f);
    textureDesc.initialState     = nvrhi::ResourceStates::Present;
    textureDesc.keepInitialState = true;

    m_frameContexts[idx].backbufferTexture =
        m_nvrhiDevice->createHandleForNativeTexture(
            nvrhi::ObjectTypes::D3D12_Resource,
            nvrhi::Object(m_frameContexts[idx].swapChainBackbuffer),
            textureDesc);

    assert(m_frameContexts[idx].backbufferTexture != nullptr);

    nvrhi::TextureDesc displayDepthDesc;
    displayDepthDesc.width            = displayWidth;
    displayDepthDesc.height           = displayHeight;
    displayDepthDesc.sampleCount      = 1;
    displayDepthDesc.format           = nvrhi::Format::D24S8;
    displayDepthDesc.debugName        = "DisplayDepthStencilBuffer";
    displayDepthDesc.isRenderTarget   = true;
    displayDepthDesc.isUAV            = false;
    displayDepthDesc.clearValue       = nvrhi::Color(1.0f, 0.0f, 0.0f, 0.0f);
    displayDepthDesc.initialState     = nvrhi::ResourceStates::DepthWrite;
    displayDepthDesc.keepInitialState = true;

    m_frameContexts[idx].displayDepthTexture = m_nvrhiDevice->createTexture(displayDepthDesc);

    assert(m_frameContexts[idx].displayDepthTexture != nullptr);

    nvrhi::TextureDesc upscaledColorDesc;
    upscaledColorDesc.width            = displayWidth;
    upscaledColorDesc.height           = displayHeight;
    upscaledColorDesc.sampleCount      = 1;
    upscaledColorDesc.sampleQuality    = 0;
    upscaledColorDesc.format           = nvrhi::Format::RGBA16_FLOAT;
    upscaledColorDesc.debugName        = "UpscaledColorBuffer";
    upscaledColorDesc.isRenderTarget   = true;
    upscaledColorDesc.isUAV            = true;
    upscaledColorDesc.clearValue       = nvrhi::Color(0.0f);
    upscaledColorDesc.initialState     = nvrhi::ResourceStates::ShaderResource;
    upscaledColorDesc.keepInitialState = true;

    m_frameContexts[idx].upscaledColorTexture = m_nvrhiDevice->createTexture(upscaledColorDesc);

    assert(m_frameContexts[idx].upscaledColorTexture != nullptr);

    nvrhi::TextureDesc sceneColorDesc;
    sceneColorDesc.width            = sceneWidth;
    sceneColorDesc.height           = sceneHeight;
    sceneColorDesc.sampleCount      = 1;
    sceneColorDesc.sampleQuality    = 0;
    sceneColorDesc.format           = nvrhi::Format::RGBA16_FLOAT;
    sceneColorDesc.debugName        = "SceneColorBuffer";
    sceneColorDesc.isRenderTarget   = true;
    sceneColorDesc.isUAV            = true;
    sceneColorDesc.clearValue       = nvrhi::Color(1.0f);
    sceneColorDesc.initialState     = nvrhi::ResourceStates::RenderTarget;
    sceneColorDesc.keepInitialState = true;

    m_frameContexts[idx].sceneColorTexture = m_nvrhiDevice->createTexture(sceneColorDesc);

    assert(m_frameContexts[idx].sceneColorTexture != nullptr);

    nvrhi::TextureDesc motionVectorsDesc;
    motionVectorsDesc.width            = sceneWidth;
    motionVectorsDesc.height           = sceneHeight;
    motionVectorsDesc.sampleCount      = 1;
    motionVectorsDesc.sampleQuality    = 0;
    motionVectorsDesc.format           = nvrhi::Format::RG16_FLOAT;
    motionVectorsDesc.debugName        = "SceneMotionVectors";
    motionVectorsDesc.isRenderTarget   = true;
    motionVectorsDesc.isUAV            = true;
    motionVectorsDesc.clearValue       = nvrhi::Color(0.0f);
    motionVectorsDesc.initialState     = nvrhi::ResourceStates::RenderTarget;
    motionVectorsDesc.keepInitialState = true;

    m_frameContexts[idx].sceneMotionVectorsTexture = m_nvrhiDevice->createTexture(motionVectorsDesc);

    assert(m_frameContexts[idx].sceneMotionVectorsTexture != nullptr);

    nvrhi::TextureDesc normalsDesc;
    normalsDesc.width            = sceneWidth;
    normalsDesc.height           = sceneHeight;
    normalsDesc.sampleCount      = 1;
    normalsDesc.format           = nvrhi::Format::RGBA8_UNORM;
    normalsDesc.debugName        = "SceneNormalsBuffer";
    normalsDesc.isRenderTarget   = true;
    normalsDesc.isUAV            = false;
    normalsDesc.clearValue       = nvrhi::Color(0.5f, 0.5f, 1.0f, 0.0f);
    normalsDesc.initialState     = nvrhi::ResourceStates::RenderTarget;
    normalsDesc.keepInitialState = true;

    m_frameContexts[idx].sceneNormalsTexture = m_nvrhiDevice->createTexture(normalsDesc);

    assert(m_frameContexts[idx].sceneNormalsTexture != nullptr);

    nvrhi::TextureDesc depthDesc;
    depthDesc.width            = sceneWidth;
    depthDesc.height           = sceneHeight;
    depthDesc.sampleCount      = 1;
    depthDesc.format           = nvrhi::Format::D24S8;
    depthDesc.debugName        = "SceneDepthStencilBuffer";
    depthDesc.isRenderTarget   = true;
    depthDesc.isUAV            = false;
    depthDesc.clearValue       = nvrhi::Color(1.0f, 0.0f, 0.0f, 0.0f);
    depthDesc.initialState     = nvrhi::ResourceStates::DepthWrite;
    depthDesc.keepInitialState = true;

    m_frameContexts[idx].depthTexture = m_nvrhiDevice->createTexture(depthDesc);

    assert(m_frameContexts[idx].depthTexture != nullptr);

    // G-buffer: the surface inputs the deferred shading pass re-evaluates the material from. No clear
    // value: a pixel is a surface only where the geometry pass wrote one, and the shading pass tells
    // that apart by the depth.
    //
    // The texture coordinates are 32 bit on purpose. Half precision quantises a coordinate of a few
    // dozen tiles to a grid whose step is larger than the per pixel gradient: neighbouring pixels
    // then snap to the same value, sample the same texel and the surface comes out as a mosaic of
    // flat blocks - and the hardware derivatives the sampler filters with are quantisation noise on
    // top of that. The forward path interpolates the same coordinates in fp32 and stays sharp, which
    // is exactly how the difference between the two paths shows up: blocky deferred, detailed
    // forward, on the same surface at the same pose.
    const nvrhi::Format gBufferFormats[3] = {nvrhi::Format::RGBA32_FLOAT, nvrhi::Format::RGBA16_UNORM, nvrhi::Format::R32_UINT};
    const char* gBufferNames[3]        = {"GBufferUV", "GBufferNormalTangent", "GBufferMaterial"};
    for (uint32 gBufferIndex = 0; gBufferIndex < 3; ++gBufferIndex)
    {
      nvrhi::TextureDesc gBufferDesc;
      gBufferDesc.width            = sceneWidth;
      gBufferDesc.height           = sceneHeight;
      gBufferDesc.sampleCount      = 1;
      gBufferDesc.format           = gBufferFormats[gBufferIndex];
      gBufferDesc.debugName        = gBufferNames[gBufferIndex];
      gBufferDesc.isRenderTarget   = true;
      gBufferDesc.isUAV            = false;
      // Written as render targets by the geometry pass and read as SRVs by the shading and the debug
      // passes within the same frame, so the kept initial state is what tells the backend where each
      // frame starts from and lets it track the transitions from there.
      gBufferDesc.initialState     = nvrhi::ResourceStates::RenderTarget;
      gBufferDesc.keepInitialState = true;

      m_frameContexts[idx].gBufferTextures[gBufferIndex] = m_nvrhiDevice->createTexture(gBufferDesc);

      assert(m_frameContexts[idx].gBufferTextures[gBufferIndex] != nullptr);
    }

    // Guides of the upscaler's denoise step (DLSS ray reconstruction): the reflectance of the
    // surface and its shading normal, resolved by the deferred shading pass from the material it
    // evaluates. Linear formats, as the feature requires; the normal is 16 bit because the packed
    // 8-bit normals of the frame buffer are too coarse to denoise against.
    const nvrhi::Format guideFormats[3] = {nvrhi::Format::RGBA8_UNORM, nvrhi::Format::RGBA8_UNORM, nvrhi::Format::RGBA16_FLOAT};
    const char* guideNames[3]           = {"GuideDiffuseAlbedo", "GuideSpecularAlbedo", "GuideNormalRoughness"};
    const nvrhi::Color guideClearValues[3] = {
        nvrhi::Color(0.0f), nvrhi::Color(0.0f), nvrhi::Color(0.0f, 0.0f, 1.0f, 0.0f)};
    for (uint32 guideIndex = 0; guideIndex < 3; ++guideIndex)
    {
      nvrhi::TextureDesc guideDesc;
      guideDesc.width            = sceneWidth;
      guideDesc.height           = sceneHeight;
      guideDesc.sampleCount      = 1;
      guideDesc.format           = guideFormats[guideIndex];
      guideDesc.debugName        = guideNames[guideIndex];
      guideDesc.isRenderTarget   = true;
      guideDesc.isUAV            = false;
      guideDesc.clearValue       = guideClearValues[guideIndex];
      guideDesc.initialState     = nvrhi::ResourceStates::RenderTarget;
      guideDesc.keepInitialState = true;

      m_frameContexts[idx].guideTextures[guideIndex] = m_nvrhiDevice->createTexture(guideDesc);

      assert(m_frameContexts[idx].guideTextures[guideIndex] != nullptr);
    }
  }

logInfo("Created Render Targets");
}

void CD3D12FrameManager::createFrameBuffers()
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

for (uint32 idx = 0; idx < m_swapChainDesc.BufferCount; idx++)
  {
    auto framebufferDesc = nvrhi::FramebufferDesc().addColorAttachment(m_frameContexts[idx].backbufferTexture)
                                                   .setDepthAttachment(m_frameContexts[idx].displayDepthTexture);

    m_frameContexts[idx].framebuffer = m_nvrhiDevice->createFramebuffer(framebufferDesc);
    assert(m_frameContexts[idx].framebuffer != nullptr);

    auto sceneFramebufferDesc = nvrhi::FramebufferDesc().addColorAttachment(m_frameContexts[idx].sceneColorTexture)
                                                    .addColorAttachment(m_frameContexts[idx].sceneMotionVectorsTexture)
                                                    .addColorAttachment(m_frameContexts[idx].sceneNormalsTexture)
                                                    .setDepthAttachment(m_frameContexts[idx].depthTexture);

    m_frameContexts[idx].sceneFramebuffer = m_nvrhiDevice->createFramebuffer(sceneFramebufferDesc);
    assert(m_frameContexts[idx].sceneFramebuffer != nullptr);

    // The geometry pass binds this one instead of the scene framebuffer when the deferred path is
    // active: same depth, the motion vectors, and the three surface targets - no scene color, no view
    // space normals, both of which the shading pass produces from the surface instead.
    auto gBufferFramebufferDesc = nvrhi::FramebufferDesc()
                                      .addColorAttachment(m_frameContexts[idx].gBufferTextures[0])
                                      .addColorAttachment(m_frameContexts[idx].gBufferTextures[1])
                                      .addColorAttachment(m_frameContexts[idx].gBufferTextures[2])
                                      .addColorAttachment(m_frameContexts[idx].sceneMotionVectorsTexture)
                                      .setDepthAttachment(m_frameContexts[idx].depthTexture);

    m_frameContexts[idx].sceneGBufferFramebuffer = m_nvrhiDevice->createFramebuffer(gBufferFramebufferDesc);
    assert(m_frameContexts[idx].sceneGBufferFramebuffer != nullptr);

    // What the deferred shading pass writes: the lit scene color and the normal guide, plus the
    // reflectance guides of the upscaler's denoise step. No depth: the pass reads the scene depth
    // and decides from it, so it cannot also be testing against it.
    auto shadingFramebufferDesc = nvrhi::FramebufferDesc()
                                      .addColorAttachment(m_frameContexts[idx].sceneColorTexture)
                                      .addColorAttachment(m_frameContexts[idx].sceneNormalsTexture)
                                      .addColorAttachment(m_frameContexts[idx].guideTextures[0])
                                      .addColorAttachment(m_frameContexts[idx].guideTextures[1])
                                      .addColorAttachment(m_frameContexts[idx].guideTextures[2]);

    m_frameContexts[idx].sceneShadingFramebuffer = m_nvrhiDevice->createFramebuffer(shadingFramebufferDesc);
    assert(m_frameContexts[idx].sceneShadingFramebuffer != nullptr);
  }
  logInfo("Created FrameBuffers");
}

void CD3D12FrameManager::releaseRenderTargets()
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  for (auto& fc : m_frameContexts)
  {
    fc.framebuffer               = nullptr;
    fc.sceneFramebuffer          = nullptr;
    fc.sceneGBufferFramebuffer   = nullptr;
    fc.sceneShadingFramebuffer   = nullptr;
    for (auto& gBufferTexture : fc.gBufferTextures)
      gBufferTexture = nullptr;
    for (auto& guideTexture : fc.guideTextures)
      guideTexture = nullptr;
    fc.backbufferTexture         = nullptr;
    fc.upscaledColorTexture      = nullptr;
    fc.displayDepthTexture       = nullptr;
    fc.sceneColorTexture         = nullptr;
    fc.sceneMotionVectorsTexture = nullptr;
    fc.sceneNormalsTexture       = nullptr;
    fc.depthTexture              = nullptr;
    fc.swapChainBackbuffer       = nullptr;
  }

  if (m_nvrhiDevice)
  {
    m_nvrhiDevice->waitForIdle();
    m_nvrhiDevice->runGarbageCollection();
  }
}

void CD3D12FrameManager::destroyFrameResources()
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  releaseRenderTargets();

  for (auto& fc : m_frameContexts)
  {
    waitForFrame(fc, m_fence);
    CloseHandle(fc.fenceEvent);
    fc.fenceEvent = nullptr;
  }

  m_fence       = nullptr;
  m_nvrhiDevice = nullptr;
  m_swapChain   = nullptr;
}

void CD3D12FrameManager::recreateRenderTargets()
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  releaseRenderTargets();
  createRenderTargets();
  createFrameBuffers();
}

void CD3D12FrameManager::resizeSwapChain()
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  if (!m_swapChain)
    return;

  HRESULT hr = m_swapChain->ResizeBuffers(
      static_cast<uint32>(m_backBufferParams.swapChainBufferCount),
      static_cast<uint32>(m_backBufferParams.backBufferWidth),
      static_cast<uint32>(m_backBufferParams.backBufferHeight),
      m_swapChainDesc.Format,
      m_swapChainDesc.Flags);

  if (FAILED(hr))
  {
    if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET)
    {
      logFatal("Failed to resize swap chain, DEVICE_REMOVED or DEVICE_RESET");
      BROKEN_INVARIANT("Swap chain resize failed with device removed/reset");
    }

    logError("Failed to resize swap chain, re-creating render targets at the current size and retrying next frame");

    DXGI_SWAP_CHAIN_DESC1 currentDesc{};
    m_swapChain->GetDesc1(&currentDesc) >> Check;
    m_swapChainDesc              = currentDesc;
    m_backBufferParams.backBufferWidth  = static_cast<int32>(currentDesc.Width);
    m_backBufferParams.backBufferHeight = static_cast<int32>(currentDesc.Height);

    m_isNeedResize.store(true, std::memory_order_relaxed);
  }
  else
  {
    DXGI_SWAP_CHAIN_DESC1 desc1{};
    m_swapChain->GetDesc1(&desc1) >> Check;
    m_swapChainDesc = desc1;
  }

  recreateRenderTargets();

  logInfo("Resize Swap Chain Completed");
}

nvrhi::IFramebuffer& CD3D12FrameManager::framebuffer(size_t idx) const
{
  return *m_frameContexts[idx].framebuffer.Get();
}

nvrhi::IFramebuffer& CD3D12FrameManager::sceneFramebuffer(size_t idx) const
{
  return *m_frameContexts[idx].sceneFramebuffer.Get();
}

nvrhi::IFramebuffer& CD3D12FrameManager::sceneGBufferFramebuffer(size_t idx) const
{
  return *m_frameContexts[idx].sceneGBufferFramebuffer.Get();
}

nvrhi::IFramebuffer& CD3D12FrameManager::sceneShadingFramebuffer(size_t idx) const
{
  return *m_frameContexts[idx].sceneShadingFramebuffer.Get();
}

FrameContext& CD3D12FrameManager::currentFrameContext()
{
  return m_frameContexts[m_currentBufferIndex];
}

FrameContext& CD3D12FrameManager::frameContext(size_t idx)
{
  return m_frameContexts[idx];
}
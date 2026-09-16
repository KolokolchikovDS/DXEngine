module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
module Engine.Graphics.Renderer;

import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.CreationParameters;
import Engine.Graphics.RHI.DX12.NativeQueue;
import Engine.Graphics.RHI.DX12.GpuProfiler;
import Engine.Graphics.Core.Types;

import Engine.Graphics.RenderPassBuilder;
import Engine.Graphics.RenderPassDescription;
import Engine.Graphics.RenderPassInstance;
import Engine.Graphics.RenderPass;
import Engine.Graphics.RenderPassRegistry;

import Engine.Foundation.CpuProfiler;
import Engine.Foundation.Math;
import Engine.Foundation.FileSystem;
import Engine.Foundation.Logger;


gfx::CRenderer::CRenderer(HWND windowHandle, int32 width, int32 height, bool startFullscreen)
  : m_frameManager{[&]
                   {
                     dx12::BackBufferParams backBufferParams;
                     backBufferParams.windowHandle     = windowHandle;
                     backBufferParams.backBufferWidth  = width;
                     backBufferParams.backBufferHeight = height;
                     backBufferParams.startFullscreen  = startFullscreen;
                     return backBufferParams;
                   }(),
                   m_deviceManager.rhiDevice(),
                   m_deviceManager.nativeFactory(),
                   m_deviceManager.nativeDevice(),
                   m_deviceManager.graphicQueue()},
    m_shaderFactory{m_deviceManager.rhiDevice(), core::getDirectoryWithExecutable() / "Shaders"},
    m_renderResources{m_deviceManager.rhiDevice(), m_frameManager},
    m_frameGraph{m_deviceManager.rhiDevice(), m_renderResources}
{
  CRenderPassBuilder builder{m_deviceManager.rhiDevice(), m_renderResources, m_frameManager, m_shaderFactory};

  registerRenderPasses(builder, m_frameGraph, m_dlssManager);

  m_dlssManager.setDevice(m_deviceManager.nativeDevice().get());
}

gfx::CRenderer::~CRenderer()
{
  m_dlssManager.shutdown();
}

void gfx::CRenderer::init()
{
  m_windowsResizedEvent = createEventHandler(&getEventStorage().OnMainWindowResized, this, &CRenderer::onWindowSizeChanged);
}

void gfx::CRenderer::setUpscalerMode(EDlssMode mode)
{
  m_dlssManager.setMode(mode, static_cast<uint32>(m_frameManager.displayWidth()), static_cast<uint32>(m_frameManager.displayHeight()));
  m_frameManager.setRenderSize(
      static_cast<int32>(m_dlssManager.renderWidth()),
      static_cast<int32>(m_dlssManager.renderHeight()));
}

void gfx::CRenderer::draw(const core::RenderPayload& renderInfo)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  const bool upscalerAllowed = m_dlssManager.isActive() &&
                               (renderInfo.renderMode == RENDER_MODE_LIT || renderInfo.renderMode == RENDER_MODE_NIGHT);
  const auto jitterOffset = upscalerAllowed ? m_dlssManager.nextJitterOffset() : Vec2{0.0f, 0.0f};
  const auto outputResolution =
      Vec2{static_cast<float>(m_frameManager.displayWidth()), static_cast<float>(m_frameManager.displayHeight())};
  m_renderResources.setUpscalerState(jitterOffset, upscalerAllowed, outputResolution);

  beginFrame();
  m_renderResources.setEnvironmentEnabled(m_environmentTexture != core::CGpuTextureId::invalid());
  m_renderResources.updateResources(renderInfo, m_frameManager.sceneFramebufferInfo());
  m_frameGraph.updateRenderPassBindingSets();
  drawFrame(renderInfo);
}

void gfx::CRenderer::beginFrame()
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);
  m_frameIndex = m_frameManager.beginFrame();
  m_renderResources.beginFrame(m_frameIndex);
  m_frameGraph.resize();
}

void gfx::CRenderer::drawFrame(const core::RenderPayload& renderInfo)
{
  core::ProfileCpu cpuProfile(__FUNCTION__, c_gfxColor);

  RenderFrameContext context;
  context.pFrameBuffer        = &m_frameManager.currentSceneFrameBuffer();
  context.pPresentFrameBuffer = &m_frameManager.currentFrameBuffer();
  context.jitterOffset        = m_renderResources.currentJitterOffset();
  context.renderView          = renderInfo.camera.view;
  context.renderProj          = renderInfo.camera.proj;
  context.prevRenderViewProj  = m_renderResources.prevRenderViewProj();

  context.environmentBakePending = m_environmentBakePending;
  context.environmentSourceIndex = m_environmentTexture != core::CGpuTextureId::invalid()
                                       ? m_renderResources.textureDescriptorIndex(m_environmentTexture)
                                       : 0;
  context.atmosphereLutsPending = m_atmosphereLutsPending;

  context.counts.instanceCount   = renderInfo.instanceTransforms.size();
  context.counts.glyphCount      = renderInfo.characters.size();
  context.counts.glyphGroups     = m_renderResources.textGroupCount();
  context.counts.debugLinesCount = renderInfo.debugLines.size();
  context.counts.frameIndex      = m_frameIndex;
  context.renderMode             = renderInfo.renderMode;
  context.cullingFlags           = renderInfo.cullingFlags;
  context.gpuStatsEnabled        = renderInfo.gpuStatsEnabled;
  context.ssaoEnabled            = renderInfo.ssaoEnabled;
  context.debugPanelRect         = renderInfo.debugPanelRect;

  auto pDevice   = m_deviceManager.rhiDevice();
  context.device = pDevice;

  auto cmdList = pDevice->createCommandList();
  cmdList->open();

  {
    dx12::ProfileGpuCmdList gpuProfile{cmdList, __FUNCTION__, dx12::c_gpuColor};
    m_frameGraph.render(cmdList, context);
  }

  // The bake passes are registered unconditionally and early out on the flag, so a frame that
  // saw it set is the frame that baked the cubemaps.
  m_environmentBakePending = false;
  // Same for the atmosphere tables, with the difference that they depend on the atmosphere
  // parameters alone and therefore outlive every later frame.
  m_atmosphereLutsPending = false;

  cmdList->close();
  pDevice->executeCommandList(cmdList);

  m_frameManager.endFrame(m_deviceManager.graphicQueue());
}


void gfx::CRenderer::onWindowSizeChanged(int32 width, int32 height)
{
  m_frameManager.resize(width, height);
  setUpscalerMode(m_dlssManager.mode());
}
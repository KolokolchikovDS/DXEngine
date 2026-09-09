module;
#include <nvrhi/nvrhi.h>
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

  registerRenderPasses(builder, m_frameGraph);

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

void gfx::CRenderer::draw(const core::RenderPayload& renderInfo)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);
  beginFrame();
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

  context.counts.instanceCount   = renderInfo.instanceTransforms.size();
  context.counts.glyphCount      = renderInfo.characters.size();
  context.counts.glyphGroups     = m_renderResources.textGroupCount();
  context.counts.debugLinesCount = renderInfo.debugLines.size();
  context.counts.frameIndex      = m_frameIndex;
  context.renderMode             = renderInfo.renderMode;
  context.cullingFlags           = renderInfo.cullingFlags;
  context.gpuStatsEnabled        = renderInfo.gpuStatsEnabled;
  context.debugPanelRect         = renderInfo.debugPanelRect;

  auto pDevice   = m_deviceManager.rhiDevice();
  context.device = pDevice;

  auto cmdList = pDevice->createCommandList();
  cmdList->open();

  {
    dx12::ProfileGpuCmdList gpuProfile{cmdList, __FUNCTION__, dx12::c_gpuColor};
    m_frameGraph.render(cmdList, context);
  }

  cmdList->close();
  pDevice->executeCommandList(cmdList);

  m_frameManager.endFrame(m_deviceManager.graphicQueue());
}


void gfx::CRenderer::onWindowSizeChanged(int32 width, int32 height)
{
  m_frameManager.resize(width, height);
}
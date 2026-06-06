module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.Renderer;

import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.CreationParameters;
import Engine.Graphics.RHI.DX12.NativeQueue;
import Engine.Graphics.Core.GpuProfiler;
import Engine.Graphics.Core.Types;

import Engine.Graphics.RenderPassBuilder;
import Engine.Graphics.RenderPassDescription;

import Engine.Foundation.CpuProfiler;
import Engine.Foundation.Math;


gfx::CRenderer::CRenderer(HWND windowHandle, int32 width, int32 height, bool startFullscreen)
  : m_frameManager{[&]
                   {
                     dx12::SBackBufferParams backBufferParams;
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
    m_renderResources{m_deviceManager.rhiDevice()},
    m_renderGraph{m_deviceManager.rhiDevice(), m_frameManager.framebufferInfo(), m_renderResources}
{
  CRenderPassBuilder builder{m_deviceManager.rhiDevice(), m_renderResources};

  CRenderPassDescriptor instanceCullDesc;

  instanceCullDesc.addResource(pushConstantsDesc(sizeof(uint32)))
                  .addResource(constantsBufferDesc(ERenderResource::FrameData))
                  .addResource(srvStructuredBufferDesc(ERenderResource::InstancesBatches))
                  .addResource(srvStructuredBufferDesc(ERenderResource::InstancesData))
                  .addResource(srvStructuredBufferDesc(ERenderResource::MeshletLods))
                  .addResource(srvStructuredBufferDesc(ERenderResource::Meshlets))
                  .addResource(uavRawBufferDesc(ERenderResource::FrameCounts))
                  .addResource(uavStructuredBufferDesc(ERenderResource::MeshletCandidates));
}

void gfx::CRenderer::init()
{
  m_windowsResizedEvent = createEventHandler(&getEventStorage().OnMainWindowResized, this, &CRenderer::onWindowSizeChanged);
}

void gfx::CRenderer::draw(const core::SceneRenderInfo& renderInfo)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);
  beginFrame();
  m_renderResources.updateResources(renderInfo, m_frameManager.framebufferInfo());
  drawFrame(renderInfo);
}

void gfx::CRenderer::beginFrame()
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);
  m_frameIndex = m_frameManager.beginFrame();
  m_renderResources.beginFrame(m_frameIndex);
}

void gfx::CRenderer::drawFrame(const core::SceneRenderInfo& renderInfo)
{
  core::ProfileCpu cpuProfile(__FUNCTION__, c_gfxColor);

  RenderResources resources;
  resources.pFrameBuffer = &m_frameManager.currentFrameBuffer();

  RenderFrameCounts frameCounts;
  frameCounts.instanceCount   = renderInfo.instanceData.size();
  frameCounts.glyphCount      = renderInfo.characters.size();
  frameCounts.debugLinesCount = renderInfo.debugLines.size();

  auto pDevice = m_deviceManager.rhiDevice();
  auto cmdList = pDevice->createCommandList();
  cmdList->open();

  {
    ProfileGpuCmdList gpuProfile{cmdList, __FUNCTION__, c_gpuColor};
    m_renderGraph.render(cmdList, resources, frameCounts);
  }

  cmdList->close();
  pDevice->executeCommandList(cmdList);

  m_frameManager.endFrame(m_deviceManager.graphicQueue());
}


void gfx::CRenderer::onWindowSizeChanged(int32 width, int32 height)
{
  m_frameManager.resize(width, height);
  m_renderGraph.resize();
}
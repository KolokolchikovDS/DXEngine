module;
#include <nvrhi/nvrhi.h>
#include  <Shared/GraphicConfig.h>
module Engine.Graphics.Renderer;

import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.CreationParameters;
import Engine.Graphics.RHI.DX12.NativeQueue;
import Engine.Graphics.Core.GpuProfiler;
import Engine.Graphics.Core.Types;

import Engine.Graphics.RenderPassBuilder;
import Engine.Graphics.RenderPassDescription;
import Engine.Graphics.RenderPassInstance;
import Engine.Graphics.RenderPass;

import Engine.Foundation.CpuProfiler;
import Engine.Foundation.Math;

import <optional>;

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
    m_frameGraph{m_deviceManager.rhiDevice(), m_frameManager.framebufferInfo(), m_renderResources}
{
  using namespace std::literals;

  CRenderPassBuilder builder{m_deviceManager.rhiDevice(), m_renderResources, m_frameManager};

  CRenderPassDesc instanceCullDesc{ERenderPassInstance::InstanceCullCompute, ERenderPassType::Compute, "InstanceCull"sv};
  instanceCullDesc.addResource(pushConstantsDesc(sizeof(uint32)))
                  .addResource(constantsBufferDesc(ERenderResource::FrameData))
                  .addResource(srvStructuredBufferDesc(ERenderResource::InstancesBatches))
                  .addResource(srvStructuredBufferDesc(ERenderResource::InstancesData))
                  .addResource(srvStructuredBufferDesc(ERenderResource::MeshletLods))
                  .addResource(srvStructuredBufferDesc(ERenderResource::Meshlets))
                  .addResource(uavRawBufferDesc(ERenderResource::FrameCounts))
                  .addResource(uavStructuredBufferDesc(ERenderResource::MeshletCandidates));

  m_frameGraph.addPass(
      builder.buildRenderPass(
          instanceCullDesc,
          [](const CRenderPass& pass, nvrhi::CommandListHandle cmdList, const RenderFrameCounts& frameCounts)
          {
            const auto& resources = pass.resourceManager();
            cmdList->clearBufferUInt(resources.getBuffer(ERenderResource::FrameCounts), 0);

            nvrhi::ComputeState state;
            state.pipeline = pass.computePipeline();
            state.addBindingSet(pass.bindingSet());
            cmdList->setComputeState(state);

            uint32 instanceCount = static_cast<uint32>(frameCounts.instanceCount);
            cmdList->setPushConstants(&instanceCount, sizeof(uint32));
            const uint32 dispatchX = (instanceCount + COMPUTE_GROUP_SIZE_X - 1) / COMPUTE_GROUP_SIZE_X;
            cmdList->dispatch(dispatchX, 1, 1);
          }));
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
    m_frameGraph.render(cmdList, resources, frameCounts);
  }

  cmdList->close();
  pDevice->executeCommandList(cmdList);

  m_frameManager.endFrame(m_deviceManager.graphicQueue());
}


void gfx::CRenderer::onWindowSizeChanged(int32 width, int32 height)
{
  m_frameManager.resize(width, height);
  m_frameGraph.resize();
}
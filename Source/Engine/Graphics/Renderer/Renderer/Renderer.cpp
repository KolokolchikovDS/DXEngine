module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
module Engine.Graphics.Renderer;
import Engine.Graphics.RenderGraph;

import Engine.Graphics.RHI.DX12.FrameManager;
import Engine.Graphics.RHI.DX12.CreationParameters;
import Engine.Graphics.RHI.DX12.NativeQueue;
import Engine.Graphics.Core.GpuProfiler;

import Engine.Foundation.CpuProfiler;
import Engine.Foundation.Math;


void gfx::CRenderer::draw(const core::SceneRenderInfo& renderInfo)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);
  beginFrame();
  updateResources(renderInfo);
  drawFrame(renderInfo);
}

void gfx::CRenderer::beginFrame()
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);
  m_frameIndex = m_frameManager.beginFrame();
}

void gfx::CRenderer::updateResources(const core::SceneRenderInfo& renderInfo)
{
  core::ProfileCpu pfCpu(__FUNCTION__, c_gfxColor);

  auto cmdList = m_deviceManager.rhiDevice()->createCommandList();
  cmdList->open();
  {
    ProfileGpuCmdList pf{cmdList, __FUNCTION__, c_gpuColor};

    const auto& instanceData = renderInfo.instanceData;
    m_buffersManager.instanceDataBuffer().updateData(cmdList, m_frameIndex, instanceData.data(), instanceData.size());
    m_buffersManager.textResources().m_textRenderQueueBuffer.updateData(cmdList, m_frameIndex, renderInfo.characters);
    m_buffersManager.debugBuffer().updateData(cmdList, m_frameIndex, renderInfo.debugLines);

    const auto& fbInfo    = m_frameManager.framebufferInfo();
    const auto& frameData = FrameData{.camera = renderInfo.camera,
                                      .resolution = Vec2{static_cast<float>(fbInfo.width), static_cast<float>(fbInfo.height)}};
    m_buffersManager.frameDataBuffer().updateData(cmdList, m_frameIndex, frameData);

    updateInstancedBatchesPayload(renderInfo);
    m_buffersManager.instancedBatchesBuffer().updateData(cmdList, m_frameIndex, m_instancedBatches.data(), m_instancedBatches.size());
  }

  cmdList->close();
  m_deviceManager.rhiDevice()->executeCommandList(cmdList);
}

void gfx::CRenderer::drawFrame(const core::SceneRenderInfo& renderInfo)
{
  core::ProfileCpu cpuProfile(__FUNCTION__, c_gfxColor);

  RenderResources resources;
  resources.instanceDataBuffer   = m_buffersManager.instanceDataBuffer().gpuBuffer(m_frameIndex);
  resources.instancedBatchBuffer = m_buffersManager.instancedBatchesBuffer().gpuBuffer(m_frameIndex);
  resources.frameDataBuffer      = m_buffersManager.frameDataBuffer().gpuBuffer(m_frameIndex);
  resources.debugLineRenderQueue = m_buffersManager.debugBuffer().gpuBuffer(m_frameIndex);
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

void gfx::CRenderer::updateInstancedBatchesPayload(const core::SceneRenderInfo& renderInfo)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  m_instancedBatches.clear();

  for (const auto& batch : renderInfo.batches)
  {
    const auto renderItem = m_buffersManager.meshletBuffer().meshletRenderItem(batch.meshId);
    if (renderItem.lod0MeshletsCount == 0)
      continue;

    InstancedBatchPayload payload;
    payload.lodsOffset      = renderItem.lodBufferOffset;
    payload.lodsCount       = renderItem.lodsCount;
    payload.instanceOffset  = batch.firstInstance;
    payload.instanceCount   = batch.instanceCount;
    payload.meshBounds      = renderItem.meshBounds;
    payload.maxMeshletCount = renderItem.lod0MeshletsCount;
    m_instancedBatches.push_back(std::move(payload));
  }
}

void gfx::CRenderer::onWindowSizeChanged(int32 width, int32 height)
{
  m_frameManager.resize(width, height);
  m_renderGraph.resize();
}
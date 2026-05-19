module;
#include <Shared/SharedRenderTypes.h>
module Engine.Graphics.Engine;

import Engine.Foundation.Math;


void gfx::CGraphicsEngine::draw(const core::SceneRenderInfo& renderInfo)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);
  beginFrame();
  updateResources(renderInfo);
  drawInternal(renderInfo);
}

void gfx::CGraphicsEngine::beginFrame() noexcept
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);
  m_currFrameIndex = m_renderer.beginFrame();
}

void gfx::CGraphicsEngine::updateResources(const core::SceneRenderInfo& renderInfo)
{
  core::ProfileCpu pfCpu(__FUNCTION__, c_gfxColor);

  auto cmdList = m_deviceManager.rhiDevice()->createCommandList();
  cmdList->open();
  {
    ProfileGpuCmdList pf{cmdList, __FUNCTION__, c_gpuColor};

    const auto& instanceData = renderInfo.instanceData;
    m_buffersManager.instanceDataBuffer().updateData(cmdList, m_currFrameIndex, instanceData.data(), instanceData.size());
    m_buffersManager.textBuffer().textRenderQueueBuffer.updateData(cmdList, m_currFrameIndex, renderInfo.characters);
    m_buffersManager.debugBuffer().updateData(cmdList, m_currFrameIndex, renderInfo.debugLines);

    const auto& fbInfo    = m_renderer.frameManager().framebufferInfo();
    const auto& frameData = FrameData{.camera = renderInfo.camera,
                                      .resolution = Vec2{static_cast<float>(fbInfo.width), static_cast<float>(fbInfo.height)}};
    m_buffersManager.frameDataBuffer().updateData(cmdList, m_currFrameIndex, frameData);

    updateInstancedBatchesPayload(renderInfo);
    m_buffersManager.instancedBatchesBuffer().updateData(cmdList, m_currFrameIndex, m_instancedBatches.data(), m_instancedBatches.size());
  }

  cmdList->close();
  m_deviceManager.rhiDevice()->executeCommandList(cmdList);
}

void gfx::CGraphicsEngine::drawInternal(const core::SceneRenderInfo& renderInfo)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  RenderResources resources;
  resources.instanceDataBuffer   = m_buffersManager.instanceDataBuffer().gpuBuffer(m_currFrameIndex);
  resources.instancedBatchBuffer = m_buffersManager.instancedBatchesBuffer().gpuBuffer(m_currFrameIndex);
  resources.frameDataBuffer      = m_buffersManager.frameDataBuffer().gpuBuffer(m_currFrameIndex);
  resources.debugLineRenderQueue = m_buffersManager.debugBuffer().gpuBuffer(m_currFrameIndex);

  RenderFrameCounts frameCounts;
  frameCounts.instanceCount   = renderInfo.instanceData.size();
  frameCounts.glyphCount      = renderInfo.characters.size();
  frameCounts.debugLinesCount = renderInfo.debugLines.size();

  m_renderer.drawFrame(resources, frameCounts);
  m_renderer.endFrame(m_deviceManager.graphicQueue());
}

void gfx::CGraphicsEngine::updateInstancedBatchesPayload(const core::SceneRenderInfo& renderInfo)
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
module;
#include <Shared/SharedRenderTypes.h>
module Engine.Graphics.Engine;

import Engine.Foundation.Math;


void gfx::CGraphicsEngine::draw(
    const ecs::CScene& scene,
    const FVector<core::CharacterRenderInfo>& text,
    const FVector<DebugLineRenderItem>& linesQueue)
{
  beginFrame();
  updateResources(scene, text, linesQueue);
  drawImpl(scene, text, linesQueue);
}

void gfx::CGraphicsEngine::beginFrame() noexcept
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);
  m_currFrameIndex = m_renderer.beginFrame();
}

void gfx::CGraphicsEngine::updateResources(
    const ecs::CScene& scene,
    const FVector<core::CharacterRenderInfo>& text,
    const FVector<DebugLineRenderItem>& linesQueue)
{
  auto cmdList = m_deviceManager.rhiDevice()->createCommandList();
  cmdList->open();
  {
    ProfileGpuCmdList pf{cmdList, __FUNCTION__, c_gpuColor};

    const auto& matrices = scene.renderQueue().matrices();
    m_buffersManager.instanceDataBuffer().updateData(cmdList, m_currFrameIndex, matrices.data(), matrices.size());
    m_buffersManager.textBuffer().textRenderQueueBuffer.updateData(cmdList, m_currFrameIndex, text);
    m_buffersManager.debugBuffer().updateData(cmdList, m_currFrameIndex, linesQueue);

    const auto& frameData = scene.frameData();
    m_buffersManager.frameDataBuffer().updateData(cmdList, m_currFrameIndex, &frameData, 1);

    const auto& fbInfo = m_renderer.frameManager().framebufferInfo();
    const MonitorData monitorData{.resolution = Vec2{static_cast<float>(fbInfo.width), static_cast<float>(fbInfo.height)}};
    m_buffersManager.monitorDataBuffer().updateData(cmdList, m_currFrameIndex, &monitorData, 1);

    updateInstancedBatchesPayload(scene);
    m_buffersManager.instancedBatchesBuffer().updateData(cmdList, m_currFrameIndex, m_instancedBatches.data(), m_instancedBatches.size());
  }

  cmdList->close();
  m_deviceManager.rhiDevice()->executeCommandList(cmdList);
}

void gfx::CGraphicsEngine::drawImpl(
    const ecs::CScene& scene,
    const FVector<core::CharacterRenderInfo>& text,
    const FVector<DebugLineRenderItem>& linesQueue)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  RenderResources resources;
  resources.instanceDataBuffer   = m_buffersManager.instanceDataBuffer().gpuBuffer(m_currFrameIndex);
  resources.instancedBatchBuffer = m_buffersManager.instancedBatchesBuffer().gpuBuffer(m_currFrameIndex);
  resources.frameDataBuffer      = m_buffersManager.frameDataBuffer().gpuBuffer(m_currFrameIndex);
  resources.monitorDataBuffer    = m_buffersManager.monitorDataBuffer().gpuBuffer(m_currFrameIndex);
  resources.debugLineRenderQueue = m_buffersManager.debugBuffer().gpuBuffer(m_currFrameIndex);

  RenderFrameCounts frameCounts;
  frameCounts.instanceCount   = scene.renderQueue().matrices().size();
  frameCounts.glyphCount      = text.size();
  frameCounts.debugLinesCount = linesQueue.size();

  m_renderer.drawFrame(resources, frameCounts);
  m_renderer.endFrame(m_deviceManager.graphicQueue());
}

void gfx::CGraphicsEngine::updateInstancedBatchesPayload(const ecs::CScene& scene)
{
  m_instancedBatches.clear();

  for (const auto& batch : scene.renderQueue().batches())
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
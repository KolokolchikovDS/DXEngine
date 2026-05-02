module;
#include <Types/SharedRenderTypes.h>
module Engine.Graphics.Engine;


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
  m_currentFrameIndex = m_renderer.beginFrame();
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
    m_buffersManager.instanceDataBuffer().updateData(cmdList, m_currentFrameIndex, matrices.data(), matrices.size());
    m_buffersManager.textBuffer().textRenderQueueBuffer.updateData(cmdList, m_currentFrameIndex, text);
    m_buffersManager.debugBuffer().updateData(cmdList, m_currentFrameIndex, linesQueue);

    const auto& frameData = scene.frameData();
    m_buffersManager.frameDataBuffer().updateData(cmdList, m_currentFrameIndex, &frameData, 1);

    const auto& fbInfo = m_renderer.frameManager().framebufferInfo();
    const MonitorData monitorData{.resolution = Vec2{static_cast<float>(fbInfo.width), static_cast<float>(fbInfo.height)}};
    m_buffersManager.monitorDataBuffer().updateData(cmdList, m_currentFrameIndex, &monitorData, 1);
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
  resources.instanceDataBuffer   = m_buffersManager.instanceDataBuffer().gpuBuffer(m_currentFrameIndex);
  resources.frameDataBuffer      = m_buffersManager.frameDataBuffer().gpuBuffer(m_currentFrameIndex);
  resources.monitorDataBuffer    = m_buffersManager.monitorDataBuffer().gpuBuffer(m_currentFrameIndex);
  resources.debugLineRenderQueue = m_buffersManager.debugBuffer().gpuBuffer(m_currentFrameIndex);

  RenderFrameContext context;
  context.batches         = scene.renderQueue().batches();
  context.text.glyphCount = static_cast<int32>(text.size());

  m_renderer.drawFrame(resources, context, static_cast<uint32>(linesQueue.size()));
  m_renderer.endFrame(m_deviceManager.graphicQueue());
}
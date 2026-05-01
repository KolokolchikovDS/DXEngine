module;
#include <Types/SharedRenderTypes.h>
module Engine.Graphics.Engine;


void gfx::CGraphicsEngine::draw(
    const ecs::CScene& scene,
    const FVector<core::SCharacterRenderInfo>& text,
    const FVector<DebugLineRenderItem>& linesQueue)
{
  beginFrame();
  updateResources(scene, text, linesQueue);
  drawImpl(scene, text, linesQueue);
}

void gfx::CGraphicsEngine::beginFrame() noexcept
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);
  m_currentIndex = m_renderer.beginFrame();
}

void gfx::CGraphicsEngine::updateResources(
    const ecs::CScene& scene,
    const FVector<core::SCharacterRenderInfo>& text,
    const FVector<DebugLineRenderItem>& linesQueue)
{
  auto& instanceBuffers = m_buffersManager.instanceBuffers();

  const auto& renderQueue = scene.renderQueue();
  const auto& matrices    = renderQueue.matrices();

  auto cmdList = m_deviceManager.rhiDevice()->createCommandList();
  cmdList->open();
  {
    ProfileGpuCmdList pf{cmdList, __FUNCTION__, c_gpuColor};
      
    instanceBuffers.instanceDataBuffer.updateBufferData(cmdList, m_currentIndex, matrices.data(), matrices.size());
    m_buffersManager.textBuffers().textRenderQueueBuffer.updateBufferData(cmdList, m_currentIndex, text);
    m_buffersManager.debugBuffer().linesRenderQueue.updateBufferData(cmdList, m_currentIndex, linesQueue);
  }

  cmdList->close();
  m_deviceManager.rhiDevice()->executeCommandList(cmdList);
}

void gfx::CGraphicsEngine::drawImpl(
    const ecs::CScene& scene,
    const FVector<core::SCharacterRenderInfo>& text,
    const FVector<DebugLineRenderItem>& linesQueue)
{
  core::ProfileCpu pf(__FUNCTION__, c_gfxColor);

  const auto& renderQueue     = scene.renderQueue();
  const auto& instanceBuffers = m_buffersManager.instanceBuffers();

  SRenderResources resources;
  resources.indexBuffer           = m_buffersManager.meshBuffer().indexBuffer();
  resources.vertexBuffer          = m_buffersManager.meshBuffer().vertexBuffer();
  resources.instanceDataBuffer    = instanceBuffers.instanceDataBuffer.gpuBuffer(m_currentIndex);
  resources.instanceIndexesBuffer = instanceBuffers.instanceIndicesBuffer.gpuBuffer(m_currentIndex);
  resources.debugLineRenderQueue  = m_buffersManager.debugBuffer().linesRenderQueue.gpuBuffer(m_currentIndex);

  SRenderFrameContext context;
  context.batches         = renderQueue.batches();
  context.frameConstants  = scene.frameConstants();
  context.text.glyphCount = static_cast<int32>(text.size());

  m_renderer.drawFrame(resources, context, static_cast<uint32>(linesQueue.size()));

  m_renderer.endFrame(m_deviceManager.graphicQueue());
}
module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.RenderGraph;


gfx::CRenderGraph::CRenderGraph(nvrhi::IDevice* device, const nvrhi::FramebufferInfoEx& fbInfo, const CGpuBuffersManager& buffManager)
{
  m_instanceCull.init(device, buffManager);
  m_meshletCull.init(device, buffManager);
  m_meshletGeo.init(device, fbInfo, buffManager);
  m_ssText.init(device, fbInfo, buffManager);
  m_composite.init(device, fbInfo);
  m_debugDraw.init(device, fbInfo, buffManager);
}

void gfx::CRenderGraph::render(nvrhi::CommandListHandle cmdList, const RenderResources& resources, const RenderFrameCounts& counts)
{
  m_instanceCull.execute(cmdList, resources, counts);
  m_meshletCull.execute(
      cmdList,
      resources,
      m_instanceCull.visibleInstancesBuffer(),
      m_instanceCull.meshletCandidatesBuffer(),
      m_instanceCull.indirectArgsBuffer(),
      m_instanceCull.frameCountsBuffer());
  m_meshletGeo.execute(cmdList, resources, counts, m_instanceCull);
  m_debugDraw.execute(cmdList, resources, counts);
  m_ssText.execute(cmdList, resources.pFrameBuffer->getFramebufferInfo(), counts);
  m_composite.execute(cmdList, resources.pFrameBuffer, m_ssText.resultTexture());
}

void gfx::CRenderGraph::resize()
{
  m_ssText.resize();
  m_composite.resize();
  m_debugDraw.resize();
}
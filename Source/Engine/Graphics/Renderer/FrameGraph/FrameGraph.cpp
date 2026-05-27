module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.FrameGraph;


gfx::CFrameGraph::CFrameGraph(nvrhi::IDevice* device, const nvrhi::FramebufferInfoEx& fbInfo, const CRenderResourceManager& buffManager)
{
  m_instanceCull.init(device, buffManager);
  m_meshletCull.init(device, buffManager);
  m_meshletGeo.init(device, fbInfo, buffManager);
  m_ssText.init(device, fbInfo, buffManager);
  m_composite.init(device, fbInfo);
  m_debugDraw.init(device, fbInfo, buffManager);
}

void gfx::CFrameGraph::render(nvrhi::CommandListHandle cmdList, const RenderResources& resources, const RenderFrameCounts& counts)
{
  m_instanceCull.execute(cmdList,  counts);
  m_meshletCull.execute(cmdList,  m_instanceCull);
  m_meshletGeo.execute(cmdList, resources, m_meshletCull, m_instanceCull);
  m_debugDraw.execute(cmdList, resources, counts);
  m_ssText.execute(cmdList, resources.pFrameBuffer->getFramebufferInfo(), counts);
  m_composite.execute(cmdList, resources.pFrameBuffer, m_ssText.resultTexture());
}

void gfx::CFrameGraph::resize()
{
  m_meshletGeo.resize();
  m_ssText.resize();
  m_composite.resize();
  m_debugDraw.resize();
}
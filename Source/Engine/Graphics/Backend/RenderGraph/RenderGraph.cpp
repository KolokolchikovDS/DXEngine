module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.RenderGraph;

import <memory>;

gfx::CRenderGraph::CRenderGraph(nvrhi::IDevice* device, const nvrhi::FramebufferInfoEx& fbInfo, const CGpuBuffersManager& buffManager)
{
  m_geoPass.init(device, fbInfo);
  m_cullPass.init(device, buffManager);
  m_meshletGPass.init(device, fbInfo, buffManager);
  m_ssTextPass.init(device, fbInfo, buffManager);
  m_compositePass.init(device, fbInfo);
  m_debugDrawPass.init(device, fbInfo, buffManager);
}

void gfx::CRenderGraph::render(nvrhi::CommandListHandle cmdList, const SRenderResources& resources, const SRenderFrameContext& context, uint32 lines)
{
  m_cullPass.execute(cmdList, resources, context);
  m_meshletGPass.execute(cmdList, resources, context, m_cullPass);
  m_debugDrawPass.execute(cmdList, resources, context, lines);
  m_ssTextPass.execute(cmdList, resources.pFrameBuffer->getFramebufferInfo(), context.text);
  m_compositePass.execute(cmdList, resources.pFrameBuffer, m_ssTextPass.resultTexture());
}

void gfx::CRenderGraph::resize()
{
  m_geoPass.resize();
  m_ssTextPass.resize();
  m_compositePass.resize();
  m_debugDrawPass.resize();
}
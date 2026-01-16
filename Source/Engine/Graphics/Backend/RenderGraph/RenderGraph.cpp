module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.RenderGraph;

import Engine.Graphics.GeometryPass;

import <memory>;


gfx::CRenderGraph::CRenderGraph(nvrhi::IDevice* device, const nvrhi::FramebufferInfoEx& fbInfo, const CGpuBuffersManager& buffManager)
{
  m_geoPass.init(device, fbInfo);
  m_meshletGPass.init(device, fbInfo, buffManager);
  m_ssTextPass.init(device, fbInfo, buffManager);
  m_compositePass.init(device, fbInfo);
}

void gfx::CRenderGraph::render(nvrhi::CommandListHandle cmdList,const SRenderResources& resources, const SRenderFrameContext& context)
{
  m_meshletGPass.execute(cmdList, resources, context);
  //m_geoPass.execute(cmdList, resources, context);
  m_ssTextPass.execute(cmdList, resources.pFrameBuffer->getFramebufferInfo(), context.text);
  m_compositePass.execute(cmdList, resources.pFrameBuffer, m_ssTextPass.resultTexture());
}

void gfx::CRenderGraph::resize()
{
  m_geoPass.resize();
  m_ssTextPass.resize();
  m_compositePass.resize();
}
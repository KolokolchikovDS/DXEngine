module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.RenderGraph;

import Engine.Graphics.GeometryPass;

import <memory>;


gfx::CRenderGraph::CRenderGraph(nvrhi::IDevice* device, const nvrhi::FramebufferInfoEx& fbInfo)
{
  m_geoPass.init(device, fbInfo);
  m_ssTextPass.init(device, fbInfo);
}

void gfx::CRenderGraph::render(const SRenderResources& resources, const SRenderFrameContext& context)
{
  m_geoPass.execute(resources, context);
  m_ssTextPass.execute(resources.pFrameBuffer->getFramebufferInfo());
}

void gfx::CRenderGraph::resize()
{
  m_geoPass.resize();
  m_ssTextPass.resize();
}
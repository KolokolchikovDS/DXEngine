module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.RenderGraph;

import Engine.Graphics.GeometryPass;

import <memory>;


gfx::CRenderGraph::CRenderGraph(nvrhi::IDevice* device, const nvrhi::FramebufferInfo& fbInfo)
{
  m_geoPass.init(device, fbInfo);
}

void gfx::CRenderGraph::render(SRenderResources resources, SRenderFrameContext context)
{
  m_geoPass.execute(std::move(resources), std::move(context));
}

void gfx::CRenderGraph::resize()
{
  m_geoPass.resize();
}
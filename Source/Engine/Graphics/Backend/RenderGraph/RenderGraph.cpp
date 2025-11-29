module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.RenderGraph;

import Engine.Graphics.GeometryPass;

import <memory>;


gfx::CRenderGraph::CRenderGraph(nvrhi::IDevice* device, const nvrhi::FramebufferInfo& fbInfo)
{
  m_geoPass.init(device, fbInfo);
}

void gfx::CRenderGraph::render(nvrhi::IFramebuffer& framebuffer, SMeshBuffers buffers, const FVector<core::SRenderItem>& items)
{
  m_geoPass.execute(framebuffer, buffers, items);
}

void gfx::CRenderGraph::resize()
{
  m_geoPass.resize();
}
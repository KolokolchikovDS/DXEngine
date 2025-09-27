module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.GraphicsEngine.RenderGraph;
import Engine.Graphics.GraphicsEngine.GeometryPass;
import <memory>;


gfx::CRenderGraph::CRenderGraph(nvrhi::IDevice* device)
{
  if (auto pGeometryPass = std::make_unique<CGeometryPass>(); pGeometryPass->init(device))
    m_renderPasses.push_back(std::move(pGeometryPass));
  
}

void gfx::CRenderGraph::render(nvrhi::IFramebuffer* framebuffer)
{
  for (auto& pRenderPass : m_renderPasses)
    pRenderPass->render(framebuffer);
}

void gfx::CRenderGraph::resize()
{
  for (auto& pRenderPass : m_renderPasses)
    pRenderPass->resize();
}
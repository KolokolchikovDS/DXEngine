module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.GraphicsEngine.GeometryPass;
import Engine.Graphics.GraphicsEngine.IRenderPass;


void gfx::CGeometryPass::init(nvrhi::IDevice* device)
{
  m_rhiDevice = device;
}

void gfx::CGeometryPass::resize(int32 width, int32 height)
{
}

void gfx::CGeometryPass::render(nvrhi::IFramebuffer* framebuffer)
{
}
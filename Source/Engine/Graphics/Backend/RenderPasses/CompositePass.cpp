module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.CompositePass;


bool gfx::CCompositePass::init(nvrhi::IDevice* device, const nvrhi::FramebufferInfo& fbInfo)
{

  return true;
}

void gfx::CCompositePass::resize()
{
}

void gfx::CCompositePass::execute(nvrhi::IFramebuffer*, nvrhi::TextureHandle)
{
}
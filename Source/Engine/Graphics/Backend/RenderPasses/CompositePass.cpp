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

bool gfx::CCompositePass::createShaders()
{
}

bool gfx::CCompositePass::createInputLayout()
{
}

bool gfx::CCompositePass::createBindingLayout()
{
}

bool gfx::CCompositePass::createGraphicPipeline(const nvrhi::FramebufferInfoEx&)
{
}
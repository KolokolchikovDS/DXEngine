module;
#include <nvrhi/nvrhi.h>
module Engine.Graphics.RenderPassUtils;

import Engine.Graphics.RenderPass;
import Engine.Graphics.RenderResourceManager;
import Engine.Foundation.CoreTypes;


nvrhi::ComputeState gfx::createComputeState(const CRenderPass& pass)
{
  nvrhi::ComputeState state;
  state.pipeline = pass.computePipeline();
  state.addBindingSet(pass.bindingSet());
  return state;
}

nvrhi::MeshletState gfx::createMeshletState(
    const CRenderPass& pass,
    nvrhi::IFramebuffer* framebuffer,
    nvrhi::MeshletPipelineHandle pipeline)
{
  nvrhi::MeshletState state;
  state.pipeline    = pipeline;
  state.framebuffer = framebuffer;
  state.addBindingSet(pass.bindingSet());
  state.viewport.addViewportAndScissorRect(framebuffer->getFramebufferInfo().getViewport());
  return state;
}

nvrhi::GraphicsState gfx::createGraphicsState(const CRenderPass& pass, nvrhi::IFramebuffer* framebuffer)
{
  nvrhi::GraphicsState state;
  state.pipeline    = pass.graphicsPipeline();
  state.framebuffer = framebuffer;
  state.addBindingSet(pass.bindingSet());
  state.viewport.addViewportAndScissorRect(framebuffer->getFramebufferInfo().getViewport());
  return state;
}

void gfx::setAlphaBlendState(nvrhi::RenderState& state)
{
  state.blendState.targets[0].blendEnable    = true;
  state.blendState.targets[0].srcBlend       = nvrhi::BlendFactor::SrcAlpha;
  state.blendState.targets[0].destBlend      = nvrhi::BlendFactor::InvSrcAlpha;
  state.blendState.targets[0].srcBlendAlpha  = nvrhi::BlendFactor::One;
  state.blendState.targets[0].destBlendAlpha = nvrhi::BlendFactor::One;
}

void gfx::clearBuffer(nvrhi::CommandListHandle cmdList, const CRenderResourceManager& resources, EBufferInstance buffer)
{
  auto handle = resources.bufferHandle(buffer);
  if (handle)
    cmdList->clearBufferUInt(handle, 0);
}
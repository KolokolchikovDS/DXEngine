module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RenderPassUtils;

import Engine.Graphics.RenderPass;
import Engine.Graphics.RenderResourceManager;
import Engine.Foundation.CoreTypes;


namespace gfx
{
  export nvrhi::ComputeState createComputeState(const CRenderPass& pass);

  export nvrhi::MeshletState createMeshletState(
      const CRenderPass& pass,
      nvrhi::IFramebuffer* framebuffer,
      nvrhi::MeshletPipelineHandle pipeline);

  export nvrhi::GraphicsState createGraphicsState(const CRenderPass& pass, nvrhi::IFramebuffer* framebuffer);

  export void setAlphaBlendState(nvrhi::RenderState& state);

  export void clearBuffer(nvrhi::CommandListHandle cmdList, const CRenderResourceManager& resources, EBufferInstance buffer);
}
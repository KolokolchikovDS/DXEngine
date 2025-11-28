module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RenderGraph;

import Engine.Graphics.IRenderPass;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;

namespace gfx
{
  export class CRenderGraph
  {
  public:
    CRenderGraph(nvrhi::IDevice*, const nvrhi::FramebufferInfo&);

    void render(nvrhi::IFramebuffer&, const FVector<core::SRenderItem>&);

    void resize();

  private:
    FVector<FUniquePtr<IRenderPass>> m_renderPasses;
  };
}
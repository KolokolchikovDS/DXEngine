module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.RenderGraph;
import Engine.Graphics.GraphicsEngine.IRenderPass;
import Engine.Foundation.CoreTypes;

namespace gfx
{
  export class CRenderGraph
  {
  public:
    CRenderGraph(nvrhi::IDevice* device);

    void render(nvrhi::IFramebuffer*);

    void resize();

  private:
    FVector<FUniquePtr<IRenderPass>> m_renderPasses;
  };
}
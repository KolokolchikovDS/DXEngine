module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.FrameGraph;

import Engine.Graphics.Core.Types;

import Engine.Graphics.RenderPass;
import Engine.Graphics.RenderPassInstance;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;


namespace gfx
{
  export class CFrameGraph
  {
  public:
    void render(nvrhi::CommandListHandle cmd, const RenderFrameContext& context)
    {
      for (const auto& pass : m_renderPasses)
        pass.execute(cmd, context);
    }

    
    void resize() {}

    void addPass(ERenderPassInstance, CRenderPass pass)
    {
      m_renderPasses.push_back(pass);
      //renderPasses.emplace(key, std::move(pass));
    }

  private:
    FVector<CRenderPass> m_renderPasses;
    //FHashFlatMap<ERenderPassInstance, CRenderPass> renderPasses;
  };
}
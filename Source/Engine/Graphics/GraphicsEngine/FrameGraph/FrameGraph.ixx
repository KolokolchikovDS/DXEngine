module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.FrameGraph;

import Engine.Graphics.Core.Types;

import Engine.Graphics.RenderPass;
import Engine.Graphics.RenderPassInstance;
import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.RenderPassBuilderUtils;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;


namespace gfx
{
  export class CFrameGraph
  {
  public:
    CFrameGraph(nvrhi::DeviceHandle device, const CRenderResourceManager& resourceManager)
      : m_device{device},
        m_resourceManager{resourceManager}
    {
    }

    void updateRenderPassBindingSets()
    {
      for (auto& pass : m_renderPasses)
        pass.updateBindingSet(createBindingSet(m_device, m_resourceManager, pass.bindingLayout(), pass.passDesc()));
    }

    void render(nvrhi::CommandListHandle cmd, const RenderFrameContext& context)
    {
      for (const auto& pass : m_renderPasses)
        pass.execute(cmd, context);
    }


    void resize()
    {
    }

    void addPass(ERenderPassInstance, CRenderPass pass)
    {
      m_renderPasses.push_back(pass);
    }

  private:
    nvrhi::DeviceHandle m_device;
    const CRenderResourceManager& m_resourceManager;

    FVector<CRenderPass> m_renderPasses;
  };
}
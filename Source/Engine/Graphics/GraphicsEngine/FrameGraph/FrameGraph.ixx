module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
export module Engine.Graphics.FrameGraph;

import Engine.Graphics.Core.Types;

import Engine.Graphics.RenderPass;
import Engine.Graphics.RenderPassInstance;
import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.RenderPassBuilderUtils;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Constants;
import Engine.Foundation.Logger;


namespace gfx
{
  export class CFrameGraph
  {
  public:
    CFrameGraph(nvrhi::DeviceHandle device, CRenderResourceManager& resourceManager)
      : m_device{device},
        m_resourceManager{resourceManager}
    {
    }

    void updateRenderPassBindingSets();

    void render(nvrhi::CommandListHandle cmd, const RenderFrameContext& context);

    void resize();

    void addPass(ERenderPassInstance, CRenderPass pass);

    const FVector<float>& passTimesMs() const { return m_passTimesMs; }
    const FVector<FString>& passNames() const { return m_passNames; }
    bool passTimesValid() const { return m_passTimesValid; }

  private:
    nvrhi::DeviceHandle m_device;
    CRenderResourceManager& m_resourceManager;

    FVector<CRenderPass> m_renderPasses;
    FVector<FString> m_passNames;
    FVector<size_t> m_passGroupIndices;

    size_t m_frameIndex = 0;
    bool m_hasPreviousSample = false;
    bool m_passTimesValid    = false;
    FVector<float> m_passTimesMs;
    FVector<nvrhi::TimerQueryHandle> m_passTimers;
  };
}
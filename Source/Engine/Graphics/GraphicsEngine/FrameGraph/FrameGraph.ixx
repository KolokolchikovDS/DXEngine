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
      ++m_frameIndex;

      const bool sampleFrame = context.gpuStatsEnabled && (m_frameIndex % GPU_STATS_SAMPLE_INTERVAL == 0);

      if (sampleFrame)
      {
        if (m_passTimers.size() != m_renderPasses.size())
        {
          m_passTimers.assign(m_renderPasses.size(), nullptr);
          m_passTimesMs.assign(m_renderPasses.size(), 0.0f);
          for (auto& timer : m_passTimers)
            timer = m_device->createTimerQuery();
        }

        if (m_hasPreviousSample)
        {
          m_passTimesValid = true;
          for (size_t index = 0; index < m_passTimers.size(); ++index)
            if (m_device->pollTimerQuery(m_passTimers[index]))
              m_passTimesMs[index] = m_device->getTimerQueryTime(m_passTimers[index]) * 1000.0f;
        }
        m_hasPreviousSample = true;
      }

      for (size_t index = 0; index < m_renderPasses.size(); ++index)
      {
        if (sampleFrame && index < m_passTimers.size() && m_passTimers[index])
          cmd->beginTimerQuery(m_passTimers[index]);

        m_renderPasses[index].execute(cmd, context);

        if (sampleFrame && index < m_passTimers.size() && m_passTimers[index])
          cmd->endTimerQuery(m_passTimers[index]);
      }

      if (sampleFrame)
      {
        auto frameCounts = m_resourceManager.bufferHandle(EBufferInstance::FrameCounts);
        auto readback    = m_resourceManager.countersReadbackBuffer(m_frameIndex);
        cmd->copyBuffer(readback, 0, frameCounts, 0, FRAME_COUNTERS_BUFFER_SIZE);

        auto lightingDebug = m_resourceManager.bufferHandle(EBufferInstance::LightingDebug);
        auto lightingRb    = m_resourceManager.lightingDebugReadbackBuffer(m_frameIndex);
        cmd->copyBuffer(lightingRb, 0, lightingDebug, 0, 64);
      }
    }


    void resize()
    {
    }

    void addPass(ERenderPassInstance, CRenderPass pass)
    {
      m_passNames.push_back(pass.passDesc().shaderName());
      m_renderPasses.push_back(std::move(pass));
    }

    const FVector<float>& passTimesMs() const { return m_passTimesMs; }
    const FVector<FString>& passNames() const { return m_passNames; }
    bool passTimesValid() const { return m_passTimesValid; }

  private:
    nvrhi::DeviceHandle m_device;
    const CRenderResourceManager& m_resourceManager;

    FVector<CRenderPass> m_renderPasses;
    FVector<FString> m_passNames;

    size_t m_frameIndex = 0;
    bool m_hasPreviousSample = false;
    bool m_passTimesValid    = false;
    FVector<float> m_passTimesMs;
    FVector<nvrhi::TimerQueryHandle> m_passTimers;
  };
}

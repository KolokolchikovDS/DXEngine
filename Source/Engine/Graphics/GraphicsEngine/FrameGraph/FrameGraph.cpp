module;
#include <nvrhi/nvrhi.h>
#include <Shared/SharedRenderTypes.h>
#include <algorithm>
module Engine.Graphics.FrameGraph;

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
  namespace
  {
    // Stats rows are grouped by pass instance: the HZB pyramid (seed + all reduce levels +
    // consolidate) collapses into a single row, and the late passes get their own row so the
    // early/late phases are distinguishable in the debug overlay.
    FString passStatsName(ERenderPassInstance passInstance)
    {
      switch (passInstance)
      {
        case ERenderPassInstance::EnvironmentBake:      return "EnvironmentBake";
        // Every atmosphere pass collapses into one stats row (times are summed).
        case ERenderPassInstance::AtmosphereLuts:       return "Atmosphere";
        case ERenderPassInstance::AtmosphereFog:        return "Atmosphere";
        // Likewise the cloud generation passes, the shadow they cast and the march over them.
        case ERenderPassInstance::CloudNoise:           return "Clouds";
        case ERenderPassInstance::CloudShadow:          return "Clouds";
        case ERenderPassInstance::Clouds:               return "Clouds";
        case ERenderPassInstance::InstanceCullShadow:   return "InstanceCull";
        case ERenderPassInstance::MeshletCullArgsShadow: return "MeshletCullArgs";
        case ERenderPassInstance::MeshletCullShadow:    return "MeshletCull";
        case ERenderPassInstance::MeshletDrawArgsShadow: return "MeshletDrawArgs";
        case ERenderPassInstance::InstanceCull:         return "InstanceCull";
        case ERenderPassInstance::MeshletCullArgs:      return "MeshletCullArgs";
        case ERenderPassInstance::MeshletCull:          return "MeshletCull";
        case ERenderPassInstance::MeshletDrawArgs:      return "MeshletDrawArgs";
        case ERenderPassInstance::MeshletDraw:           return "MeshletDraw";
        case ERenderPassInstance::SunShadow:            return "SunShadow";
        case ERenderPassInstance::SkyBackground:        return "SkyBackground";
        case ERenderPassInstance::SpotShadow:           return "SpotShadow";
        case ERenderPassInstance::PointShadow:          return "PointShadow";
        case ERenderPassInstance::CullingDepth:         return "CullingDepth";
        case ERenderPassInstance::HzbBuild:             return "HzbBuild";
        case ERenderPassInstance::ResetCounters:        return "ResetCounters";
        case ERenderPassInstance::InstanceCullLate:     return "InstanceCull Late";
        case ERenderPassInstance::MeshletCullArgsLate:  return "MeshletCullArgs Late";
        case ERenderPassInstance::MeshletCullLate:      return "MeshletCull Late";
        case ERenderPassInstance::MeshletDrawArgsLate:  return "MeshletDrawArgs Late";
        case ERenderPassInstance::MeshletDrawLate:      return "MeshletDraw Late";
        case ERenderPassInstance::MeshletDrawTransparent: return "MeshletDraw Transparent";
        case ERenderPassInstance::SceneColorCopy:       return "SceneColorCopy";
        // The XeGTAO chain collapses into one stats row (times are summed).
        case ERenderPassInstance::XegtaoPrefilter:
        case ERenderPassInstance::XegtaoMain:
        case ERenderPassInstance::XegtaoDenoise:
        case ERenderPassInstance::XegtaoDenoise2:
        case ERenderPassInstance::XegtaoDenoiseLast:
        case ERenderPassInstance::XegtaoResolve:         return "XEGTAO";
        case ERenderPassInstance::HzbBuildUpdate:       return "HzbBuild";
        case ERenderPassInstance::MeshletCullUpdate:    return "MeshletCull Update";
        case ERenderPassInstance::Bloom:                return "Bloom";
        case ERenderPassInstance::FrustumDebug:         return "FrustumDebug";
        case ERenderPassInstance::ScreenSpaceText:      return "ScreenSpaceText";
        case ERenderPassInstance::Composite:            return "Composite";
        case ERenderPassInstance::DebugDraw:            return "DebugDraw";
        case ERenderPassInstance::RtSmoke:              return "RtSmoke";
        case ERenderPassInstance::Tonemap:              return "Tonemap";
        case ERenderPassInstance::DlssUpscale:          return "DLSS Upscale";
        default:                                        return "?";
      }
    }
  }

  void CFrameGraph::updateRenderPassBindingSets()
  {
    for (auto& pass : m_renderPasses)
    {
      // Resourceless passes carry no bindings (see buildRenderPass).
      if (!pass.bindingLayout())
        continue;
      pass.updateBindingSet(createBindingSet(m_device, m_resourceManager, pass.bindingLayout(), pass.passDesc()));
    }
  }

  void CFrameGraph::render(nvrhi::CommandListHandle cmd, const RenderFrameContext& context)
  {
    ++m_frameIndex;

    const bool sampleFrame = context.gpuStatsEnabled && (m_frameIndex % GPU_STATS_SAMPLE_INTERVAL == 0);

    if (sampleFrame)
    {
      if (m_passTimers.size() != m_renderPasses.size())
      {
        m_passTimers.assign(m_renderPasses.size(), nullptr);
        m_passTimesMs.assign(m_passNames.size(), 0.0f);
        for (auto& timer : m_passTimers)
          timer = m_device->createTimerQuery();
      }

      if (m_hasPreviousSample)
      {
        m_passTimesValid = true;
        std::fill(m_passTimesMs.begin(), m_passTimesMs.end(), 0.0f);
        for (size_t idx = 0; idx < m_passTimers.size(); ++idx)
          if (m_device->pollTimerQuery(m_passTimers[idx]))
            m_passTimesMs[m_passGroupIndices[idx]] += m_device->getTimerQueryTime(m_passTimers[idx]) * 1000.0f;
      }
      m_hasPreviousSample = true;
    }

    for (size_t idx = 0; idx < m_renderPasses.size(); ++idx)
    {
      if (sampleFrame && idx < m_passTimers.size() && m_passTimers[idx])
        cmd->beginTimerQuery(m_passTimers[idx]);

      m_renderPasses[idx].execute(cmd, context);

      if (sampleFrame && idx < m_passTimers.size() && m_passTimers[idx])
        cmd->endTimerQuery(m_passTimers[idx]);
    }

    if (context.gpuStatsEnabled)
    {
      auto frameCounts = m_resourceManager.bufferHandle(EBufferInstance::FrameCounts);
      m_resourceManager.copyCounters(cmd, frameCounts, m_frameIndex);
    }
  }

  void CFrameGraph::resize()
  {
    m_resourceManager.resizeWindowTextures();
  }

  void CFrameGraph::addPass(ERenderPassInstance, CRenderPass pass)
  {
    const auto statsName = passStatsName(pass.passDesc().passInstance());

    const auto statsIt   = std::find(m_passNames.begin(), m_passNames.end(), statsName);
    const size_t groupIdx = static_cast<size_t>(std::distance(m_passNames.begin(), statsIt));
    if (groupIdx == m_passNames.size())
      m_passNames.push_back(statsName);

    m_passGroupIndices.push_back(groupIdx);
    m_renderPasses.push_back(std::move(pass));
  }
}
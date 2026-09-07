module;
#include <Shared/SharedRenderTypes.h>
module Engine.App.CullingSettings;

import Engine.App.ToggleButton;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.InputConstants;
import Engine.Runtime.Input.System;
import Engine.Runtime.Gameplay.Ecs.Scene;

void app::CCullingSettings::handleInput(const input::CInputSystem& input, ecs::CScene& scene)
{
  if (m_cullingToggle.poll(input.keyboardAction(c_toggleCulling)->isTriggered()))
  {
    m_cullingEnabled = !m_cullingEnabled;
    scene.setCpuCullingEnabled(m_cullingEnabled);
  }

  if (m_occlusionToggle.poll(input.keyboardAction(c_toggleOcclusion)->isTriggered()))
    m_cullingFlags ^= CULL_FLAG_GPU_OCCLUSION_HZB;

  if (m_cullingPreviewToggle.poll(input.keyboardAction(c_toggleCullingPreview)->isTriggered()))
  {
    m_cullingPreviewActive = !m_cullingPreviewActive;
    if (m_cullingPreviewActive)
      scene.freezeCullingCamera();
    else
      scene.unfreezeCullingCamera();
  }
}

uint32 app::CCullingSettings::finalizeFlags(bool gpuStatsEnabled) const noexcept
{
  uint32 cullingFlags = m_cullingEnabled ? m_cullingFlags : 0u;
  if (m_cullingPreviewActive)
    cullingFlags |= CULL_FLAG_CULLING_PREVIEW;
  if (gpuStatsEnabled)
    cullingFlags |= CULL_FLAG_GPU_STATS;
  return cullingFlags;
}
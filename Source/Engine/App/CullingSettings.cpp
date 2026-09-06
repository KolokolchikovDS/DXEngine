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
    constexpr uint32 c_allCullingFlags = CULL_FLAG_CPU | CULL_FLAG_GPU_INSTANCE | CULL_FLAG_GPU_MESHLET | CULL_FLAG_GPU_OCCLUSION_HZB;

    m_cullingFlags = (m_cullingFlags != 0) ? 0u : c_allCullingFlags;
    scene.setCpuCullingEnabled((m_cullingFlags & CULL_FLAG_CPU) != 0);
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
  uint32 cullingFlags = m_cullingFlags;
  if (m_cullingPreviewActive)
    cullingFlags |= CULL_FLAG_CULLING_PREVIEW;
  if (gpuStatsEnabled)
    cullingFlags |= CULL_FLAG_GPU_STATS;
  return cullingFlags;
}
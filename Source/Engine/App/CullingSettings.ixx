module;
#include <Shared/SharedRenderTypes.h>
export module Engine.App.CullingSettings;

import Engine.App.ToggleButton;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.InputConstants;
import Engine.Runtime.Input.System;
import Engine.Runtime.Gameplay.Ecs.Scene;

export namespace app
{
  export class CCullingSettings
  {
  public:
    void handleInput(const input::CInputSystem& input, ecs::CScene& scene);

    uint32 finalizeFlags(bool gpuStatsEnabled) const noexcept;

    bool cullingPreviewActive() const noexcept { return m_cullingPreviewActive; }

  private:
    uint32 m_cullingFlags = CULL_FLAG_CPU | CULL_FLAG_GPU_INSTANCE | CULL_FLAG_GPU_MESHLET | CULL_FLAG_GPU_OCCLUSION_HZB;
    bool m_cullingEnabled = true;
    CToggleButton m_cullingToggle;
    CToggleButton m_occlusionToggle;
    CToggleButton m_cullingPreviewToggle;
    bool m_cullingPreviewActive = false;
  };
}

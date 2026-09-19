export module Engine.App.CloudShadowSettings;

import Engine.App.ToggleButton;

import Engine.Foundation.InputConstants;
import Engine.Runtime.Input.System;

export namespace app
{
  // Whether the scene shading lets the cloud layer take its share of the sun. The shadow map is
  // built either way; this is what the shading asks before it reads it.
  export class CCloudShadowSettings
  {
  public:
    void handleInput(const input::CInputSystem& input);

    bool enabled() const noexcept { return m_enabled; }

  private:
    bool m_enabled = true;
    CToggleButton m_toggle;
  };
}

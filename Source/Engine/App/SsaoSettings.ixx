export module Engine.App.SsaoSettings;

import Engine.App.ToggleButton;

import Engine.Foundation.InputConstants;
import Engine.Runtime.Input.System;

export namespace app
{
  export class CSsaoSettings
  {
  public:
    void handleInput(const input::CInputSystem& input);

    bool enabled() const noexcept { return m_enabled; }

  private:
    // Off by default: the current implementation leaves visible artifacts, and the ray traced path
    // will replace the ambient term it feeds anyway.
    bool m_enabled = false;
    CToggleButton m_toggle;
  };
}

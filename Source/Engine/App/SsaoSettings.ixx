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
    bool m_enabled = true;
    CToggleButton m_toggle;
  };
}

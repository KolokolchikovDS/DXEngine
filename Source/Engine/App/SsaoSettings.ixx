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
    bool useXegtao() const noexcept { return m_enabled && m_useXegtao && !m_useCacao; }
    bool useCacao() const noexcept { return m_enabled && m_useCacao; }

  private:
    bool m_enabled = true;
    bool m_useXegtao = false;
    bool m_useCacao = false;
    CToggleButton m_toggle;
    CToggleButton m_backendToggle;
  };
}

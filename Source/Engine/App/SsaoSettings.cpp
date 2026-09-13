module Engine.App.SsaoSettings;

import Engine.Foundation.InputConstants;
import Engine.Runtime.Input.System;

void app::CSsaoSettings::handleInput(const input::CInputSystem& input)
{
  if (m_toggle.poll(input.keyboardAction(c_toggleSsao)->isTriggered()))
    m_enabled = !m_enabled;
}

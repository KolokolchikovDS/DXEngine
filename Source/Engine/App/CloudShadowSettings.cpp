module Engine.App.CloudShadowSettings;

import Engine.Foundation.InputConstants;
import Engine.Runtime.Input.System;

void app::CCloudShadowSettings::handleInput(const input::CInputSystem& input)
{
  if (m_toggle.poll(input.keyboardAction(c_toggleCloudShadows)->isTriggered()))
    m_enabled = !m_enabled;
}

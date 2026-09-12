module Engine.App.SsaoSettings;

import Engine.Foundation.InputConstants;
import Engine.Runtime.Input.System;

void app::CSsaoSettings::handleInput(const input::CInputSystem& input)
{
  if (m_toggle.poll(input.keyboardAction(c_toggleSsao)->isTriggered()))
    m_enabled = !m_enabled;
  // G cycles backends: Legacy -> XeGTAO -> CACAO -> Legacy.
  if (m_backendToggle.poll(input.keyboardAction(c_toggleXegtao)->isTriggered()))
  {
    if (!m_useXegtao && !m_useCacao)
      m_useXegtao = true;
    else if (m_useXegtao)
    {
      m_useXegtao = false;
      m_useCacao  = true;
    }
    else
      m_useCacao = false;
  }
}

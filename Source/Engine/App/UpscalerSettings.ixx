export module Engine.App.UpscalerSettings;

import Engine.App.ToggleButton;

import Engine.Runtime.Input.System;
import Engine.Foundation.InputConstants;
import Engine.Graphics.DLSS;


namespace app
{
  export class CUpscalerSettings
  {
  public:
    void handleInput(const input::CInputSystem& input)
    {
      if (m_toggle.poll(input.keyboardAction(c_toggleUpscaler)->isTriggered()))
      {
        constexpr gfx::EDlssMode c_modeCycle[] = {
            gfx::EDlssMode::Off,
            gfx::EDlssMode::DLAA,
            gfx::EDlssMode::UltraQuality,
            gfx::EDlssMode::Quality,
            gfx::EDlssMode::Balanced,
            gfx::EDlssMode::MaxPerformance,
            gfx::EDlssMode::UltraPerformance,
        };

        m_modeIndex = (m_modeIndex + 1) % (sizeof(c_modeCycle) / sizeof(c_modeCycle[0]));
        m_mode      = c_modeCycle[m_modeIndex];
      }
    }

    gfx::EDlssMode mode() const { return m_mode; }

  private:
    CToggleButton m_toggle;
    gfx::EDlssMode m_mode = gfx::EDlssMode::Off;
    size_t m_modeIndex    = 0;
  };
}
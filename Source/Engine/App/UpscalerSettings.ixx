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
      if (m_dlaaToggle.poll(input.keyboardAction(c_toggleDlaa)->isTriggered()))
        m_dlaaEnabled = !m_dlaaEnabled;

      if (m_upscalerToggle.poll(input.keyboardAction(c_toggleUpscaler)->isTriggered()))
      {
        // Switching to a DLSS mode turns DLAA off; the DLSS cycle itself holds no DLAA entry.
        // NOTE: UltraQuality is omitted: this Streamline/NGX combination reports it as an
        // unsupported mode and a failed SetOptions poisons the DLSS context permanently.
        m_dlaaEnabled = false;

        constexpr gfx::EDlssMode c_modeCycle[] = {
            gfx::EDlssMode::Off,
            gfx::EDlssMode::Quality,
            gfx::EDlssMode::Balanced,
            gfx::EDlssMode::MaxPerformance,
            gfx::EDlssMode::UltraPerformance,
        };

        m_modeIndex = (m_modeIndex + 1) % (sizeof(c_modeCycle) / sizeof(c_modeCycle[0]));
        m_mode      = c_modeCycle[m_modeIndex];
      }
    }

    gfx::EDlssMode mode() const noexcept { return m_dlaaEnabled ? gfx::EDlssMode::DLAA : m_mode; }

  private:
    CToggleButton m_dlaaToggle;
    CToggleButton m_upscalerToggle;
    // The engine starts on DLAA: the frame is rendered at the display resolution and reconstructed,
    // which is the sharpest the upscaler chain gets and the mode the other passes are tuned against.
    bool m_dlaaEnabled       = true;
    gfx::EDlssMode m_mode    = gfx::EDlssMode::Off;
    size_t m_modeIndex       = 0;
  };
}

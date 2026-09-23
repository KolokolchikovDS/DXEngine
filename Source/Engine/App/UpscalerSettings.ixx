export module Engine.App.UpscalerSettings;

import Engine.App.ToggleButton;

import Engine.Runtime.Input.System;
import Engine.Foundation.InputConstants;
import Engine.Foundation.Logger;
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

      // The denoise of the ray traced lighting: it only bites inside the ray traced path, but the
      // switch is latched here with the rest of the upscaler chain so every frame reports what it
      // would run.
      if (m_rayReconstructionToggle.poll(input.keyboardAction(c_toggleRayReconstruction)->isTriggered()))
      {
        m_rayReconstructionEnabled = !m_rayReconstructionEnabled;
        logInfo("Ray reconstruction ", m_rayReconstructionEnabled ? "on" : "off");
      }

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
    bool rayReconstructionEnabled() const noexcept { return m_rayReconstructionEnabled; }

  private:
    CToggleButton m_dlaaToggle;
    CToggleButton m_upscalerToggle;
    CToggleButton m_rayReconstructionToggle;
    // The engine starts on DLAA: the frame is rendered at the display resolution and reconstructed,
    // which is the sharpest the upscaler chain gets and the mode the other passes are tuned against.
    bool m_dlaaEnabled       = true;
    // The denoise is on by default: the ray traced lighting path is built around it, and the frames
    // that do not run it stay on the plain (noisy) upscale.
    bool m_rayReconstructionEnabled = true;
    gfx::EDlssMode m_mode    = gfx::EDlssMode::Off;
    size_t m_modeIndex       = 0;
  };
}

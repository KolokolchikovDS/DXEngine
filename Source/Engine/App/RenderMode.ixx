module;
#include <Shared/SharedRenderTypes.h>
export module Engine.App.RenderMode;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.InputConstants;
import Engine.Runtime.Input.System;

export namespace app
{
  export class CRenderMode
  {
  public:
    // rayTracingAvailable gates the ray tracing debug views: on a device without inline ray queries
    // they would present a target nothing writes to.
    void handleInput(const input::CInputSystem& input, bool rayTracingAvailable);

    uint32 value() const noexcept { return m_renderMode; }

    // The lighting path of the frame: the forward pixel shader shades as it draws; the deferred path
    // stores the surfaces and shades them in the deferred pass; the ray traced path shades deferred as
    // well but takes its sun shadows from the traced pass. One key steps through the three.
    enum class ELightingPath
    {
      ForwardRaster,
      DeferredRaster,
      RayTraced,
    };

    ELightingPath lightingPath() const noexcept { return m_lightingPath; }
    bool deferredEnabled() const noexcept { return m_lightingPath != ELightingPath::ForwardRaster; }
    bool rtPathEnabled() const noexcept { return m_lightingPath == ELightingPath::RayTraced; }
    // Isolation switches within the ray traced path (no effect elsewhere): B takes the ReSTIR DI
    // direct light out (the shading falls back to the raster sun and local lights), H takes the traced
    // sun out (the shading falls back to the cascades). Either one cleaning the image names its stage.
    bool rtDirectEnabled() const noexcept { return m_rtDirectEnabled; }
    bool rtSunTracedEnabled() const noexcept { return m_rtSunTracedEnabled; }
    bool rtResamplingEnabled() const noexcept { return m_rtResamplingEnabled; }
    // The traced indirect light (the probe volume) on/off, another isolation switch inside the ray
    // traced path: off leaves the ambient to the environment cubes.
    bool ddgiEnabled() const noexcept { return m_ddgiEnabled; }
    float ddgiBounceScale() const noexcept { return m_ddgiBounceScale; }
    bool rtReflectionsEnabled() const noexcept { return m_rtReflectionsEnabled; }
    bool rtAOEnabled() const noexcept { return m_rtAOEnabled; }
    // The lighting scenario the frame is staged for: the day and night keys set it, every other mode -
    // the debug views included - leaves it where it is. The ray traced light buffer carries one class of
    // lights (the sun by day, the fixtures by night), so a debug view that moved the scenario would
    // inspect a light set the scene is not lit by at all: the resampled direct light of the night scene
    // shows the lamps, and its X view shows what the night staging actually produced.
    bool nightLighting() const noexcept { return m_nightLighting; }
    // Short name for the debug overlay, so the active step of the path keys is always visible.
    const char* pathName() const noexcept
    {
      switch (m_lightingPath)
      {
        case ELightingPath::ForwardRaster: return "Forward";
        case ELightingPath::DeferredRaster: return "Deferred";
        case ELightingPath::RayTraced: return "Ray Traced";
      }
      return "?";
    }

  private:
    // A keyboard action reports Triggered for as long as its key is held (and the key repeats while it
    // is down), so a key that has to act once per press latches its trigger: this reports the first
    // frame of a press only. The mode keys that set a fixed mode do not need it - repeating them is
    // idempotent - but the cycling one would run through all of its modes while the key is held.
    class CKeyPress
    {
    public:
      bool poll(bool triggered) noexcept
      {
        const bool pressed = triggered && !m_held;
        m_held             = triggered;
        return pressed;
      }

    private:
      bool m_held = false;
    };

    uint32 m_renderMode = RENDER_MODE_LIT;
    ELightingPath m_lightingPath = ELightingPath::ForwardRaster;
    CKeyPress m_gBufferKey{};
    CKeyPress m_pathKey{};
    CKeyPress m_rtDirectKey{};
    CKeyPress m_rtSunKey{};
    CKeyPress m_rtResampleKey{};
    CKeyPress m_ddgiKey{};
    CKeyPress m_ddgiBounceKey{};
    CKeyPress m_rtReflectionsKey{};
    CKeyPress m_rtAOKey{};
    bool m_rtDirectEnabled = true;
    bool m_rtSunTracedEnabled = true;
    bool m_rtResamplingEnabled = true;
    bool m_ddgiEnabled = true;
    // 0 = the probes keep only their first bounce, 1 = the share in EngineSettings, 2 = twice it.
    float m_ddgiBounceScale = 1.0f;
    // The traced specular reflections of the ray traced path (key F): off leaves the specular ambient to
    // the environment cube alone.
    bool m_rtReflectionsEnabled = true;
    // The traced ambient occlusion of the ray traced path (key C): off leaves the ambient's occlusion
    // to the screen space estimate.
    bool m_rtAOEnabled = true;
    bool m_nightLighting = false;
  };
}

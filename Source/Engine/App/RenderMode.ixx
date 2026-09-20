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

    // The lighting path: the forward pixel shader shades as it draws, the deferred pass shades the
    // surfaces the geometry pass stored. Toggled at runtime, no resource is created or rebuilt.
    bool deferredEnabled() const noexcept { return m_deferredShading; }

    // The ray traced lighting path: the frame shades through the deferred pass as well, but the sun
    // shadows come from tracing the scene instead of the cascade maps. Available only on a device
    // with inline ray queries; entering it turns the deferred pass on, because the geometry pass has
    // to store the surfaces before the traced shadows are consumed.
    bool rtPathEnabled() const noexcept { return m_rtPath; }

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
    bool m_deferredShading = false;
    bool m_rtPath = false;
    CKeyPress m_gBufferKey{};
    CKeyPress m_deferredKey{};
    CKeyPress m_rtPathKey{};
  };
}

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

  private:
    uint32 m_renderMode = RENDER_MODE_LIT;
  };
}

module;
#include <Shared/SharedRenderTypes.h>
module Engine.App.RenderMode;

import Engine.Foundation.InputConstants;
import Engine.Foundation.Logger;
import Engine.Runtime.Input.System;

void app::CRenderMode::handleInput(const input::CInputSystem& input, bool rayTracingAvailable)
{
  if (input.keyboardAction(c_renderModeLit)->isTriggered())
    m_renderMode = RENDER_MODE_LIT;
  if (input.keyboardAction(c_renderModeNight)->isTriggered())
    m_renderMode = RENDER_MODE_NIGHT;
  if (input.keyboardAction(c_renderModeMeshletsDebug)->isTriggered())
    m_renderMode = RENDER_MODE_MESHLET_COLOR;
  if (input.keyboardAction(c_renderModeWireframe)->isTriggered())
    m_renderMode = RENDER_MODE_WIREFRAME;
  if (input.keyboardAction(c_renderModeNormalsDebug)->isTriggered())
    m_renderMode = RENDER_MODE_NORMALS;
  if (input.keyboardAction(c_renderModeHzbDebug)->isTriggered())
    m_renderMode = RENDER_MODE_HZB_DEBUG;
  if (input.keyboardAction(c_renderModeMotionVectors)->isTriggered())
    m_renderMode = RENDER_MODE_MOTION_VECTORS;
  if (input.keyboardAction(c_renderModeSsao)->isTriggered())
    m_renderMode = RENDER_MODE_SSAO;
  if (input.keyboardAction(c_renderModeNormalsRt)->isTriggered())
    m_renderMode = RENDER_MODE_NORMALS_RT;
  if (rayTracingAvailable && input.keyboardAction(c_renderModeRtDebug)->isTriggered())
    m_renderMode = RENDER_MODE_RT_DEBUG;
  // One key cycles the three G-buffer views; a press from any other mode starts at the first, and the
  // latch keeps a held key from running through them.
  if (m_gBufferKey.poll(input.keyboardAction(c_renderModeGBuffer)->isTriggered()))
    m_renderMode = m_renderMode == RENDER_MODE_GBUFFER_NORMAL ? RENDER_MODE_GBUFFER_UV
                   : m_renderMode == RENDER_MODE_GBUFFER_UV ? RENDER_MODE_GBUFFER_MATERIAL
                                                            : RENDER_MODE_GBUFFER_NORMAL;
  // One key turns the deferred path on and off; the latch keeps a held key from flipping it every frame.
  if (m_deferredKey.poll(input.keyboardAction(c_toggleDeferred)->isTriggered()))
    m_deferredShading = !m_deferredShading;
  // One key turns the ray traced lighting path on and off. Without inline ray queries the device has
  // no structure to trace, so the key reports it once and the frame stays on the raster path.
  if (m_rtPathKey.poll(input.keyboardAction(c_toggleRtPath)->isTriggered()))
  {
    if (!rayTracingAvailable)
    {
      static bool s_reportedUnavailable = false;
      if (!s_reportedUnavailable)
      {
        s_reportedUnavailable = true;
        logWarning("The ray traced lighting path needs inline ray queries: this device reports none, staying on the raster path");
      }
    }
    else
    {
      m_rtPath = !m_rtPath;
    }
  }
}

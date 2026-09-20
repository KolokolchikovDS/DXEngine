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
  // One key steps the lighting path forward: forward raster -> deferred raster -> ray traced shadows ->
  // back to forward. The latch keeps a held key from running through the states. Without inline ray
  // queries the device has no structure to trace, so the ray traced step is skipped (reported once) and
  // the cycle closes back to the forward path.
  if (m_pathKey.poll(input.keyboardAction(c_toggleDeferred)->isTriggered()))
  {
    if (m_lightingPath == ELightingPath::RayTraced)
    {
      m_lightingPath = ELightingPath::ForwardRaster;
    }
    else if (m_lightingPath == ELightingPath::ForwardRaster)
    {
      m_lightingPath = ELightingPath::DeferredRaster;
    }
    else if (rayTracingAvailable)
    {
      m_lightingPath = ELightingPath::RayTraced;
    }
    else
    {
      m_lightingPath = ELightingPath::ForwardRaster;
      static bool s_reportedUnavailable = false;
      if (!s_reportedUnavailable)
      {
        s_reportedUnavailable = true;
        logWarning("The ray traced lighting path needs inline ray queries: this device reports none, its steps are skipped");
      }
    }
  }
}

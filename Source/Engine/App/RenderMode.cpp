module;
#include <Shared/SharedRenderTypes.h>
module Engine.App.RenderMode;

import Engine.Foundation.InputConstants;
import Engine.Foundation.Logger;
import Engine.Runtime.Input.System;

void app::CRenderMode::handleInput(const input::CInputSystem& input, bool rayTracingAvailable)
{
  // The day and night keys are the ones that set the lighting scenario the frame stages its ray traced
  // light buffer for; every other mode below is a view and leaves it alone.
  if (input.keyboardAction(c_renderModeLit)->isTriggered())
  {
    m_renderMode    = RENDER_MODE_LIT;
    m_nightLighting = false;
  }
  if (input.keyboardAction(c_renderModeNight)->isTriggered())
  {
    m_renderMode    = RENDER_MODE_NIGHT;
    m_nightLighting = true;
  }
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
  if (rayTracingAvailable && input.keyboardAction(c_renderModeRtdi)->isTriggered())
    m_renderMode = RENDER_MODE_RTDI;
  // One key cycles the three G-buffer views; a press from any other mode starts at the first, and the
  // latch keeps a held key from running through them.
  if (m_gBufferKey.poll(input.keyboardAction(c_renderModeGBuffer)->isTriggered()))
    m_renderMode = m_renderMode == RENDER_MODE_GBUFFER_NORMAL ? RENDER_MODE_GBUFFER_UV
                   : m_renderMode == RENDER_MODE_GBUFFER_UV ? RENDER_MODE_GBUFFER_MATERIAL
                                                            : RENDER_MODE_GBUFFER_NORMAL;
  // One key steps the lighting path forward: forward raster -> deferred raster -> ray traced shadows ->
  // back to forward. The latch keeps a held key from running through the states. Without inline ray
  // queries the device has no structure to trace, so the ray traced step is skipped (reported once) and
  // the cycle closes back to the forward path. Two bindings (T and P) drive the same step: the latch
  // polls their OR, so holding one key never double-steps when the other is pressed.
  const bool pathStepTriggered = input.keyboardAction(c_toggleDeferred)->isTriggered() ||
                                 input.keyboardAction(c_toggleDeferredAlt)->isTriggered();
  if (m_pathKey.poll(pathStepTriggered))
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
  // Isolation switches within the ray traced path: B takes the ReSTIR DI direct light out, H the
  // traced sun. Outside that path both flags are inert. Each toggle is logged so the overlay state
  // below can be matched against what is actually shading.
  if (m_rtDirectKey.poll(input.keyboardAction(c_toggleRtDirect)->isTriggered()))
  {
    m_rtDirectEnabled = !m_rtDirectEnabled;
    logInfo("Ray traced direct light (RTXDI): ", m_rtDirectEnabled ? "on" : "off");
  }
  if (m_rtSunKey.poll(input.keyboardAction(c_toggleRtSun)->isTriggered()))
  {
    m_rtSunTracedEnabled = !m_rtSunTracedEnabled;
    logInfo("Ray traced sun shadows: ", m_rtSunTracedEnabled ? "on" : "off");
  }
  // V keeps the resampling pass at the pixel's own initial samples: noisy, but nothing temporal
  // survives - reservoirs, motion vectors and the previous G-buffer all drop out of the image.
  if (m_rtResampleKey.poll(input.keyboardAction(c_toggleRtResample)->isTriggered()))
  {
    m_rtResamplingEnabled = !m_rtResamplingEnabled;
    logInfo("ReSTIR spatio-temporal resampling: ", m_rtResamplingEnabled ? "on" : "off");
  }
  if (m_ddgiBounceKey.poll(input.keyboardAction(c_toggleDdgiBounce)->isTriggered()))
  {
    m_ddgiBounceScale = m_ddgiBounceScale >= 4.0f ? 0.0f : (m_ddgiBounceScale <= 0.0f ? 1.0f : m_ddgiBounceScale * 2.0f);
    logInfo("The second bounce of the traced indirect light: ",
            m_ddgiBounceScale == 0.0f ? "off" : (m_ddgiBounceScale == 1.0f ? "the base share" : (m_ddgiBounceScale == 2.0f ? "twice the base share" : "four times it, a full bounce")));
  }
  if (m_rtAOKey.poll(input.keyboardAction(c_toggleRtAO)->isTriggered()))
  {
    m_rtAOEnabled = !m_rtAOEnabled;
    logInfo("Traced ambient occlusion: ", m_rtAOEnabled ? "on" : "off");
  }

  if (m_rtReflectionsKey.poll(input.keyboardAction(c_toggleRtReflections)->isTriggered()))
  {
    m_rtReflectionsEnabled = !m_rtReflectionsEnabled;
    logInfo("Traced specular reflections: ", m_rtReflectionsEnabled ? "on" : "off");
  }

  // L takes the traced indirect light out: the ambient falls back to the environment cubes, which is
  // the A/B the volume is judged by - same frame, same camera, one term.
  if (m_ddgiKey.poll(input.keyboardAction(c_toggleDdgi)->isTriggered()))
  {
    m_ddgiEnabled = !m_ddgiEnabled;
    logInfo("Traced indirect light (DDGI probes): ", m_ddgiEnabled ? "on" : "off");
  }
}

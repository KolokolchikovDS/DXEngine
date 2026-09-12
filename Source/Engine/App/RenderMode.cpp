module;
#include <Shared/SharedRenderTypes.h>
module Engine.App.RenderMode;

import Engine.Foundation.InputConstants;
import Engine.Runtime.Input.System;

void app::CRenderMode::handleInput(const input::CInputSystem& input)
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
  if (input.keyboardAction(c_renderModeCacaoDepth)->isTriggered())
    m_renderMode = RENDER_MODE_CACAO_DEPTH;
  if (input.keyboardAction(c_renderModeCacaoNormals)->isTriggered())
    m_renderMode = RENDER_MODE_CACAO_NORMALS;
  if (input.keyboardAction(c_renderModeCacaoAO)->isTriggered())
    m_renderMode = RENDER_MODE_CACAO_AO;
}

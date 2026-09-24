export module Engine.Foundation.InputConstants;

export
{
  constexpr auto c_moveRight               = "MoveRight";
  constexpr auto c_moveLeft                = "MoveLeft";
  constexpr auto c_moveForward             = "MoveForward";
  constexpr auto c_moveBackward            = "MoveBackward";
  constexpr auto c_moveUp                  = "MoveUp";
  constexpr auto c_moveDown                = "MoveDown";
  constexpr auto c_acceleration            = "Acceleration";
  constexpr auto c_renderModeLit           = "RenderModeLit";
  constexpr auto c_renderModeNight         = "RenderModeNight";
  constexpr auto c_renderModeMeshletsDebug = "RenderModeMeshletsDebug";
  constexpr auto c_renderModeWireframe     = "RenderModeWireframe";
  constexpr auto c_renderModeNormalsDebug  = "RenderModeNormalsDebug";
  constexpr auto c_renderModeHzbDebug      = "RenderModeHzbDebug";
  constexpr auto c_renderModeMotionVectors = "RenderModeMotionVectors";
  constexpr auto c_renderModeSsao          = "RenderModeSsao";
  constexpr auto c_renderModeNormalsRt     = "RenderModeNormalsRt";
  constexpr auto c_renderModeRtDebug       = "RenderModeRtDebug";
  constexpr auto c_renderModeRtdi          = "RenderModeRtdi";
  constexpr auto c_renderModeGBuffer       = "RenderModeGBuffer";
  constexpr auto c_toggleDeferred          = "ToggleDeferred"; // steps the lighting path: forward -> deferred -> ray traced
  constexpr auto c_toggleDeferredAlt       = "ToggleDeferredAlt"; // same step on the documented key (see App.cpp)
  constexpr auto c_toggleRtDirect          = "ToggleRtDirect"; // ReSTIR DI direct light on/off within the ray traced path
  constexpr auto c_toggleRtSun             = "ToggleRtSun"; // traced sun shadows on/off within the ray traced path
  constexpr auto c_toggleRtResample        = "ToggleRtResample"; // spatio-temporal reuse on/off within the resampling pass
  constexpr auto c_toggleRayReconstruction = "ToggleRayReconstruction"; // denoise of the ray traced lighting on/off
  constexpr auto c_toggleDdgi              = "ToggleDdgi"; // traced indirect light (probe volume) on/off
  constexpr auto c_toggleDdgiBounce        = "ToggleDdgiBounce"; // the second bounce of that light, for A/B
  constexpr auto c_toggleRtReflections     = "ToggleRtReflections"; // traced specular reflections on/off
  constexpr auto c_toggleRtAO              = "ToggleRtAO"; // traced ambient occlusion on/off
  constexpr auto c_toggleTextTest          = "ToggleTextTest";
  constexpr auto c_toggleOcclusion         = "ToggleOcclusion";
  constexpr auto c_toggleCullingPreview    = "ToggleCullingPreview";
  constexpr auto c_toggleDebug             = "ToggleDebug";
  constexpr auto c_toggleUpscaler           = "ToggleUpscaler";
  constexpr auto c_toggleDlaa              = "ToggleDlaa";
  constexpr auto c_toggleCulling           = "ToggleCulling";
  constexpr auto c_toggleSsao              = "ToggleSsao";
  constexpr auto c_toggleCloudShadows      = "ToggleCloudShadows";
  constexpr auto c_rotateCamera            = "RotateCamera";
  constexpr auto c_cancelLoad              = "CancelLoad";
  constexpr auto c_sceneMenuUp              = "SceneMenuUp";
  constexpr auto c_sceneMenuDown            = "SceneMenuDown";
  constexpr auto c_sceneMenuConfirm         = "SceneMenuConfirm";
}
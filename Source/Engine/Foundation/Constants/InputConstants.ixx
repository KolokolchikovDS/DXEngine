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
  constexpr auto c_renderModeGBuffer       = "RenderModeGBuffer";
  constexpr auto c_toggleDeferred          = "ToggleDeferred"; // steps the lighting path: forward -> deferred -> ray traced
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
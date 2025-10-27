export module Engine.Runtime.GameObject.CameraComponent:Info;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;

namespace gameObj
{
  export struct SPerspectiveCameraInfo
  {
    float zNear          = 1.0f;
    float zFar           = 10000.0f;
    float verticalFov    = math::degToRad(60.0f);
    float viewportAspect = 3.0f / 4.0f;
  };

  enum class EOrthoSizing : uint8
  {
    FitHeight, // width = height * aspect
    FitWidth, // height = width / aspect
    Explicit // width/height setting explicit
  };

  export struct SOrthographicCameraInfo
  {
    EOrthoSizing sizing  = EOrthoSizing::FitHeight;
    float zNear          = 1.0f;
    float zFar           = 10000.0f;
    float viewWidth      = 10.0f;
    float viewHeight     = 10.0f;
    float viewportAspect = 3.0f / 4.0f;
  };

}
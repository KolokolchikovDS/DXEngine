export module Engine.Runtime.Systems.CameraInfo;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;
import Engine.Foundation.Math;

namespace sys
{
  export struct SPerspectiveCameraInfo
  {
    float zNear          = 1.0f;
    float zFar           = 10000.0f;
    float verticalFov    = math::degToRad(60.0f);
    float viewportAspect = 3.0f / 4.0f;
  };

  export enum class EOrthoSizing : uint8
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


  
  export class CCameraInfoSystem
  {
    struct SPerspectiveCameraData
    {
      math::CMatrix m_projMatrix;
      SPerspectiveCameraInfo m_info;
    };

    struct SOrthographicCameraData
    {
      math::CMatrix m_projMatrix;
      SOrthographicCameraInfo m_info;
    };
  
    
  public:
    CCameraInfoSystem() = default;


    private:
   FHashFlatMap<EntityId, SPerspectiveCameraData>  m_perspectiveCameras;
    
  };
}
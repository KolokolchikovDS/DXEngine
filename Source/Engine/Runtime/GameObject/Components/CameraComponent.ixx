export module Engine.Runtime.GameObject.CameraComponent;
import :Info;

import Engine.Runtime.Scene.Node;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;

namespace object
{
  export class CPerspectiveCameraComponent final 
  {
  public:
    explicit CPerspectiveCameraComponent(const SPerspectiveCameraInfo& info = SPerspectiveCameraInfo{});


    void setCameraInfo(const SPerspectiveCameraInfo& info);

    const SPerspectiveCameraInfo& info() const noexcept;

    const math::CMatrix& projectionMatrix() const;

  private:
    void updateMatrix();

    
    math::CMatrix m_projMatrix;
    SPerspectiveCameraInfo m_info;
  };


  export class COrthographicCameraComponent final 
  {
  public:
    explicit COrthographicCameraComponent(const SOrthographicCameraInfo& info = SOrthographicCameraInfo{});
    

    void setCameraInfo(const SOrthographicCameraInfo& info);


    const SOrthographicCameraInfo& info() const noexcept;

    const math::CMatrix& projectionMatrix() const;

  private:
    void updateMatrix();

    
    math::CMatrix m_projMatrix;
    SOrthographicCameraInfo m_info;
  };
}
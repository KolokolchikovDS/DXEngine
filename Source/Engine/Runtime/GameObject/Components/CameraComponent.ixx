export module Engine.Runtime.GameObject.CameraComponent;
import :Info;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Runtime.Systems.CameraInfo;


namespace object
{
  export class CPerspectiveCameraComponent final 
  {
  public:
    explicit CPerspectiveCameraComponent(const sys::SPerspectiveCameraInfo& info = sys::SPerspectiveCameraInfo{});
    
    void setCameraInfo(const sys::SPerspectiveCameraInfo& info);
    const sys::SPerspectiveCameraInfo& info() const noexcept;
    const math::CMatrix& projectionMatrix() const;

  private:
    void updateMatrix();
    
    math::CMatrix m_projMatrix;
    sys::SPerspectiveCameraInfo m_info;
  };


  export class COrthographicCameraComponent final 
  {
  public:
    explicit COrthographicCameraComponent(const sys::SOrthographicCameraInfo& info = sys::SOrthographicCameraInfo{});
    
    void setCameraInfo(const sys::SOrthographicCameraInfo& info);
    const sys::SOrthographicCameraInfo& info() const noexcept;
    const math::CMatrix& projectionMatrix() const;

  private:
    void updateMatrix();
    
    math::CMatrix m_projMatrix;
    sys::SOrthographicCameraInfo m_info;
  };
}
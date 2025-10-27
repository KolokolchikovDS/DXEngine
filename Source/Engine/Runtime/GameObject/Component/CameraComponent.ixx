export module Engine.Runtime.GameObject.CameraComponent;
import :Info;
import Engine.Runtime.GameObject.BaseComponent;
import Engine.Runtime.Scene.Node;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;

namespace gameObj
{
  export class CPerspectiveCameraComponent final : public CBaseComponent
  {
  public:
    explicit CPerspectiveCameraComponent(const SPerspectiveCameraInfo& info);
    ~CPerspectiveCameraComponent() override = default;

    void setCameraInfo(const SPerspectiveCameraInfo& info);

    const SPerspectiveCameraInfo& info() const noexcept;

    const math::CMatrix& projectionMatrix() const;

  private:
    void updateMatrix();

    
    math::CMatrix m_projMatrix;
    SPerspectiveCameraInfo m_info;
  };


  export class COrthographicCameraComponent final : public CBaseComponent
  {
  public:
    explicit COrthographicCameraComponent(const SOrthographicCameraInfo& info);

    ~COrthographicCameraComponent() override = default;

    void setCameraInfo(const SOrthographicCameraInfo& info);


    const SOrthographicCameraInfo& info() const noexcept;

    const math::CMatrix& projectionMatrix() const;

  private:
    void updateMatrix();

    
    math::CMatrix m_projMatrix;
    SOrthographicCameraInfo m_info;
  };
}
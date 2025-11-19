export module Engine.Runtime.GameObject.CameraComponent;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Runtime.Systems.Camera;
import Engine.Foundation.ObjectId;


namespace object
{
  export class CCameraComponent
  {
  public:
    explicit CCameraComponent(
        core::CObjectId ownerId,
        sys::CCameraSystem& system,
        const sys::SPerspectiveCameraInfo& info,
        bool isMainCamera = false)
      : m_ownerId{ownerId},
        m_system{&system}
    {
      m_system->attachCamera(m_ownerId, info, isMainCamera);
    }

    explicit CCameraComponent(
        core::CObjectId ownerId,
        sys::CCameraSystem& system,
        const sys::SOrthographicCameraInfo& info,
        bool isMainCamera = false)
      : m_ownerId{ownerId},
        m_system{&system}
    {
      m_system->attachCamera(m_ownerId, info, isMainCamera);
    }

    ~CCameraComponent()
    {
      m_system->detachCamera(m_ownerId);
    }

    void setAsMainCamera() noexcept
    {
      m_system->setMainCamera(m_ownerId);
    }
    
  private:
    core::CObjectId m_ownerId = core::CObjectId::invalid();
    sys::CCameraSystem* m_system;
  };
}
export module Engine.Runtime.GameObject.CameraComponent;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Runtime.Gameplay.Systems.Camera;
import Engine.Foundation.ObjectId;


namespace gameplay
{
  export class CCameraComponent
  {
  public:
    explicit CCameraComponent(
        core::CObjectId ownerId,
        gameplay::CCameraSystem& system,
        const gameplay::SPerspectiveCameraInfo& info,
        bool isMainCamera = false)
      : m_ownerId{ownerId},
        m_cameraSystem{&system}
    {
      m_cameraSystem->attachCamera(m_ownerId, info, isMainCamera);
    }

    explicit CCameraComponent(
        core::CObjectId ownerId,
        gameplay::CCameraSystem& system,
        const gameplay::SOrthographicCameraInfo& info,
        bool isMainCamera = false)
      : m_ownerId{ownerId},
        m_cameraSystem{&system}
    {
      m_cameraSystem->attachCamera(m_ownerId, info, isMainCamera);
    }

    CCameraComponent(const CCameraComponent&)            = delete;
    CCameraComponent& operator=(const CCameraComponent&) = delete;

    CCameraComponent(CCameraComponent&& other) noexcept
      : m_ownerId(other.m_ownerId),
        m_cameraSystem(other.m_cameraSystem)
    {
      other.m_ownerId      = core::CObjectId::invalid();
      other.m_cameraSystem = nullptr;
    }

    CCameraComponent& operator=(CCameraComponent&& other) noexcept
    {
      if (this != &other)
      {
        if (isValid())
          m_cameraSystem->detachCamera(m_ownerId);

        m_ownerId            = other.m_ownerId;
        m_cameraSystem       = other.m_cameraSystem;
        other.m_ownerId      = core::CObjectId::invalid();
        other.m_cameraSystem = nullptr;
      }
      return *this;
    }

    ~CCameraComponent()
    {
      m_cameraSystem->detachCamera(m_ownerId);
    }

    void setAsMainCamera() noexcept
    {
      m_cameraSystem->setMainCamera(m_ownerId);
    }

    math::CMatrix projectionMatrix() const { return m_cameraSystem->projectionMatrix(m_ownerId); }

  private:
    bool isValid() const { return m_ownerId != core::CObjectId::invalid() && m_cameraSystem != nullptr; }

    core::CObjectId m_ownerId = core::CObjectId::invalid();
    gameplay::CCameraSystem* m_cameraSystem;
  };
}
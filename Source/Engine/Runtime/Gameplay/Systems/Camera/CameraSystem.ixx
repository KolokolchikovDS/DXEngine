export module Engine.Runtime.Gameplay.Systems.Camera;
export import :Export;
export import :Data;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.ObjectId;


namespace gameplay
{
  export class CCameraSystem
  {
  public:
    CCameraSystem() = default;

    CCameraSystem(const CCameraSystem&)            = delete;
    CCameraSystem& operator=(const CCameraSystem&) = delete;

    void attachCamera(core::CObjectId id, const gameplay::SPerspectiveCameraInfo& info, bool isMainCamera = false)
    {
      CPerspectiveCameraData data(info);
      m_perspectiveCameras.emplace(id, data);
      if (isMainCamera)
        m_mainPerspectiveCameraId = id;
    }

    void attachCamera(core::CObjectId id, const gameplay::SOrthographicCameraInfo& info, bool isMainCamera = false)
    {
      COrthographicCameraData data(info);
      m_orthographicCameras.emplace(id, data);
      if (isMainCamera)
        m_mainOrthographicCameraId = id;
    }

    math::CMatrix projectionMatrix(core::CObjectId id) const
    {
      if (const auto it = m_perspectiveCameras.find(id); it != m_perspectiveCameras.end())
        return it->second.projMatrix();
      if (const auto it = m_orthographicCameras.find(id); it != m_orthographicCameras.end())
        return it->second.matrix();
      return math::CMatrix{};
    }

    void detachCamera(core::CObjectId id)
    {
      if (m_perspectiveCameras.contains(id))
        m_perspectiveCameras.erase(id);
      if (m_orthographicCameras.contains(id))
        m_orthographicCameras.erase(id);
    }

    void setMainCamera(core::CObjectId id) noexcept
    {
      if (m_perspectiveCameras.contains(id) || m_orthographicCameras.contains(id))
        m_mainPerspectiveCameraId = id;
    }

    const CPerspectiveCameraData& mainPerspectiveCameraData() const noexcept { return m_perspectiveCameras.at(m_mainPerspectiveCameraId); }
    const COrthographicCameraData& mainOrthographicCameraData() const noexcept { return m_orthographicCameras.at(m_mainOrthographicCameraId); }
    core::CObjectId mainPerspectiveCameraId() const noexcept {return m_mainPerspectiveCameraId;}
    core::CObjectId mainOrthographicCameraId() const noexcept {return m_mainOrthographicCameraId;}

  private:
    FHashFlatMap<core::CObjectId, CPerspectiveCameraData> m_perspectiveCameras;
    FHashFlatMap<core::CObjectId, COrthographicCameraData> m_orthographicCameras;
    core::CObjectId m_mainPerspectiveCameraId  = core::CObjectId::invalid();
    core::CObjectId m_mainOrthographicCameraId = core::CObjectId::invalid();
  };
}
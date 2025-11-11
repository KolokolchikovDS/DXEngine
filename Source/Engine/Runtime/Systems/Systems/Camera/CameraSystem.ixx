export module Engine.Runtime.Systems.Camera;
export import :Export;
import :Data;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;
import Engine.Foundation.Math;


namespace sys
{
  export class CCameraSystem
  {
  public:
    CCameraSystem() = default;

    EntityId mainCameraId() const noexcept { return m_mainCameraId; }

    math::CMatrix mainCameraViewMatrix() const
    {
      return projectionMatrix(m_mainCameraId);
    }

    void attachCamera(EntityId id, const sys::SPerspectiveCameraInfo& info, bool isMainCamera = false)
    {
      CPerspectiveCameraData data(info);
      m_perspectiveCameras.emplace(id, data);
      if (isMainCamera)
        m_mainCameraId = id;
    }

    void attachCamera(EntityId id, const sys::SOrthographicCameraInfo& info, bool isMainCamera = false)
    {
      COrthographicCameraData data(info);
      m_orthographicCameras.emplace(id, data);
      if (isMainCamera)
        m_mainCameraId = id;
    }

    math::CMatrix projectionMatrix(EntityId id) const
    {
      if (const auto it = m_perspectiveCameras.find(id); it != m_perspectiveCameras.end())
        return it->second.matrix();
      if (const auto it = m_orthographicCameras.find(id); it != m_orthographicCameras.end())
        return it->second.matrix();
      return math::CMatrix{};
    }

    void detachCamera(EntityId id)
    {
      if (m_perspectiveCameras.contains(id))
        m_perspectiveCameras.erase(id);
      if (m_orthographicCameras.contains(id))
        m_orthographicCameras.erase(id);
    }

    void setMainCamera(EntityId id) noexcept
    {
      if (m_perspectiveCameras.contains(id) || m_orthographicCameras.contains(id))
        m_mainCameraId = id;
    }

  private:
    FHashFlatMap<EntityId, CPerspectiveCameraData> m_perspectiveCameras;
    FHashFlatMap<EntityId, COrthographicCameraData> m_orthographicCameras;
    EntityId m_mainCameraId = -1;
  };
}
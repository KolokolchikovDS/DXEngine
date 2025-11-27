export module Engine.Runtime.Systems.Camera;
export import :Export;
import :Data;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Foundation.ObjectId;


namespace sys
{
  export class CCameraSystem
  {
  public:
    CCameraSystem() = default;

    core::CObjectId mainCameraId() const noexcept { return m_mainCameraId; }

    math::CMatrix mainCameraViewMatrix() const
    {
      return projectionMatrix(m_mainCameraId);
    }

    void attachCamera(core::CObjectId id, const sys::SPerspectiveCameraInfo& info, bool isMainCamera = false)
    {
      CPerspectiveCameraData data(info);
      m_perspectiveCameras.emplace(id, data);
      if (isMainCamera)
        m_mainCameraId = id;
    }

    void attachCamera(core::CObjectId id, const sys::SOrthographicCameraInfo& info, bool isMainCamera = false)
    {
      COrthographicCameraData data(info);
      m_orthographicCameras.emplace(id, data);
      if (isMainCamera)
        m_mainCameraId = id;
    }

    math::CMatrix projectionMatrix(core::CObjectId id) const
    {
      if (const auto it = m_perspectiveCameras.find(id); it != m_perspectiveCameras.end())
        return it->second.matrix();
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
        m_mainCameraId = id;
    }

  private:
    FHashFlatMap<core::CObjectId, CPerspectiveCameraData> m_perspectiveCameras;
    FHashFlatMap<core::CObjectId, COrthographicCameraData> m_orthographicCameras;
    core::CObjectId m_mainCameraId = core::CObjectId::invalid();
  };
}
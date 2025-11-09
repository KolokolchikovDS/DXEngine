export module Engine.Runtime.Systems.Camera;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;
import Engine.Foundation.Math;

namespace sys
{
  float clampFovRad(float fov)
  {
    constexpr float minF = math::degToRad(1.0f);
    constexpr float maxF = math::degToRad(175.0f);
    return math::clamp(fov, minF, maxF);
  }

  void validateNearFar(float& zn, float& zf)
  {
    constexpr float eps = 1e-5f;
    if (zn <= eps)
      zn = eps;
    if (zf <= zn + eps)
      zf = zn + 1.0f;
  }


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


  export class CCameraSystem
  {
    class CPerspectiveCameraData
    {
    public:
      explicit CPerspectiveCameraData(const sys::SPerspectiveCameraInfo& info = SPerspectiveCameraInfo{})
      {
        setCameraInfo(info);
      }

      void setCameraInfo(const sys::SPerspectiveCameraInfo& info)
      {
        m_info             = info;
        m_info.verticalFov = clampFovRad(info.verticalFov);
        validateNearFar(m_info.zNear, m_info.zFar);
        updateMatrix();
      }

      void updateMatrix()
      {
        m_projMatrix = math::createPerspectiveFovLH(m_info.verticalFov, m_info.viewportAspect, m_info.zNear, m_info.zFar);
      }

      math::CMatrix matrix() const noexcept
      {
        return m_projMatrix;
      }

    private:
      math::CMatrix m_projMatrix;
      SPerspectiveCameraInfo m_info;
    };

    class COrthographicCameraData
    {
    public:
      explicit COrthographicCameraData(const sys::SOrthographicCameraInfo& info = SOrthographicCameraInfo{})
      {
        setCameraInfo(info);
      }

      void setCameraInfo(const sys::SOrthographicCameraInfo& info)
      {
        m_info = info;
        validateNearFar(m_info.zNear, m_info.zFar);
        m_info.viewWidth  = math::max(m_info.viewWidth, 1e-6f);
        m_info.viewHeight = math::max(m_info.viewHeight, 1e-6f);
        updateMatrix();
      }

      void updateMatrix()
      {
        float width  = m_info.viewWidth;
        float height = m_info.viewHeight;

        switch (m_info.sizing)
        {
        case sys::EOrthoSizing::FitHeight:
          height = m_info.viewHeight;
          width = height * math::max(m_info.viewportAspect, 1e-6f);
          break;

        case sys::EOrthoSizing::FitWidth:
          width = m_info.viewWidth;
          height = width / math::max(m_info.viewportAspect, 1e-6f);
          break;

        case sys::EOrthoSizing::Explicit:
          break;
        }

        m_projMatrix = math::createOrthoLH(width, height, m_info.zNear, m_info.zFar);
      }

      math::CMatrix matrix() const noexcept
      {
        return m_projMatrix;
      }

    private:
      math::CMatrix m_projMatrix;
      SOrthographicCameraInfo m_info;
    };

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

  public:
    CCameraSystem() = default;

  private:
    FHashFlatMap<EntityId, CPerspectiveCameraData> m_perspectiveCameras;
    FHashFlatMap<EntityId, COrthographicCameraData> m_orthographicCameras;
    EntityId m_mainCameraId = -1;
  };
}
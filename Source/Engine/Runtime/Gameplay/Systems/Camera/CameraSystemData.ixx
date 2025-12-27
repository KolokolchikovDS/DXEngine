export module Engine.Runtime.Gameplay.Systems.Camera:Data;
import :Export;
import Engine.Foundation.Math;
import Engine.Foundation.CoreTypes;


namespace gameplay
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

  export class CPerspectiveCameraData
  {
  public:
    explicit CPerspectiveCameraData(const gameplay::SPerspectiveCameraInfo& info = SPerspectiveCameraInfo{})
    {
      setCameraInfo(info);
    }

    void setCameraInfo(const gameplay::SPerspectiveCameraInfo& info)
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

    math::CMatrix projMatrix() const noexcept
    {
      return m_projMatrix;
    }

  private:
    math::CMatrix m_projMatrix;
    SPerspectiveCameraInfo m_info;
  };

  export class COrthographicCameraData
  {
  public:
    explicit COrthographicCameraData(const gameplay::SOrthographicCameraInfo& info = SOrthographicCameraInfo{})
    {
      setCameraInfo(info);
    }

    void setCameraInfo(const gameplay::SOrthographicCameraInfo& info)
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
      case gameplay::EOrthoSizing::FitHeight:
        height = m_info.viewHeight;
        width = height * math::max(m_info.viewportAspect, 1e-6f);
        break;

      case gameplay::EOrthoSizing::FitWidth:
        width = m_info.viewWidth;
        height = width / math::max(m_info.viewportAspect, 1e-6f);
        break;

      case gameplay::EOrthoSizing::Explicit:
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
}
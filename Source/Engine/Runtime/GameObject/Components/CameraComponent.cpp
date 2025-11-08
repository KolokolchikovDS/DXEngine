module Engine.Runtime.GameObject.CameraComponent;
import Engine.Runtime.Systems.CameraInfo;

namespace 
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
}


namespace object
{
  CPerspectiveCameraComponent::CPerspectiveCameraComponent(const sys::SPerspectiveCameraInfo& info)
  {
    setCameraInfo(info);
  }

  void CPerspectiveCameraComponent::setCameraInfo(const sys::SPerspectiveCameraInfo& info)
  {
    m_info             = info;
    m_info.verticalFov = clampFovRad(info.verticalFov);
    validateNearFar(m_info.zNear, m_info.zFar);
    updateMatrix();
  }

  const sys::SPerspectiveCameraInfo& CPerspectiveCameraComponent::info() const noexcept
  { return m_info; }

  const math::CMatrix& CPerspectiveCameraComponent::projectionMatrix() const
  { return m_projMatrix; }

  void CPerspectiveCameraComponent::updateMatrix()
  {
    m_projMatrix = math::createPerspectiveFovLH(m_info.verticalFov, m_info.viewportAspect, m_info.zNear, m_info.zFar);
  }

  COrthographicCameraComponent::COrthographicCameraComponent(const sys::SOrthographicCameraInfo& info)
  {
    setCameraInfo(info);
  }

  void COrthographicCameraComponent::setCameraInfo(const sys::SOrthographicCameraInfo& info)
  {
    m_info = info;
    validateNearFar(m_info.zNear, m_info.zFar);
    m_info.viewWidth  = math::max(m_info.viewWidth, 1e-6f);
    m_info.viewHeight = math::max(m_info.viewHeight, 1e-6f);
    updateMatrix();
  }

  const sys::SOrthographicCameraInfo& COrthographicCameraComponent::info() const noexcept
  { return m_info; }

  const math::CMatrix& COrthographicCameraComponent::projectionMatrix() const
  { return m_projMatrix; }

  void COrthographicCameraComponent::updateMatrix()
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
}

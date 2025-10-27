export module Engine.Runtime.GameObject.CameraComponent;
import Engine.Runtime.GameObject.BaseComponent;
import Engine.Runtime.Scene.Node;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;

namespace gameObj
{
  inline float clampFovRad(float fov);
  inline void validateNearFar(float& zn, float& zf);

  export struct SPerspectiveCameraInfo
  {
    float zNear          = 1.0f;
    float zFar           = 10000.0f;
    float verticalFov    = math::degToRad(60.0f);
    float viewportAspect = 3.0f / 4.0f;
  };

  enum class EOrthoSizing : uint8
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


  class CCameraComponent : public CBaseComponent
  {
  public:
    explicit CCameraComponent(const FString& name)
    {
    }

    ~CCameraComponent() override = default;
    virtual const math::CMatrix& projectionMatrix() const = 0;
  };


  export class CPerspectiveCameraComponent final : public CCameraComponent
  {
  public:
    explicit CPerspectiveCameraComponent(const SPerspectiveCameraInfo& info, const FString& name)
      : CCameraComponent(name)
    {
      setCameraInfo(info);
    }

    ~CPerspectiveCameraComponent() override = default;

    void setCameraInfo(const SPerspectiveCameraInfo& info)
    {
      m_info             = info;
      m_info.verticalFov = clampFovRad(info.verticalFov);
      validateNearFar(m_info.zNear, m_info.zFar);
      updateMatrix();
    }

    const SPerspectiveCameraInfo& info() const noexcept { return m_info; }

    const math::CMatrix& projectionMatrix() const override { return m_projMatrix; }

  private:
    void updateMatrix()
    {
      m_projMatrix = math::createPerspectiveFovLH(m_info.verticalFov, m_info.viewportAspect, m_info.zNear, m_info.zFar);
    }


    math::CMatrix m_projMatrix;
    SPerspectiveCameraInfo m_info;
  };


  export class COrthographicCameraComponent final : public CCameraComponent
  {
  public:
    explicit COrthographicCameraComponent(const SOrthographicCameraInfo& info, const FString& name)
      : CCameraComponent(name)
    {
      setCameraInfo(info);
    }

    ~COrthographicCameraComponent() override = default;

    void setCameraInfo(const SOrthographicCameraInfo& info)
    {
      m_info = info;
      validateNearFar(m_info.zNear, m_info.zFar);
      m_info.viewWidth  = math::max(m_info.viewWidth, 1e-6f);
      m_info.viewHeight = math::max(m_info.viewHeight, 1e-6f);
      updateMatrix();
    }

    const SOrthographicCameraInfo& info() const noexcept { return m_info; }

    const math::CMatrix& projectionMatrix() const override { return m_projMatrix; }

  private:
    void updateMatrix()
    {
      float width  = m_info.viewWidth;
      float height = m_info.viewHeight;

      switch (m_info.sizing)
      {
      case EOrthoSizing::FitHeight:
        height = m_info.viewHeight;
        width = height * math::max(m_info.viewportAspect, 1e-6f);
        break;

      case EOrthoSizing::FitWidth:
        width = m_info.viewWidth;
        height = width / math::max(m_info.viewportAspect, 1e-6f);
        break;

      case EOrthoSizing::Explicit:
        break;
      }

      m_projMatrix = math::createOrthoLH(width, height, m_info.zNear, m_info.zFar);
    }


    math::CMatrix m_projMatrix;
    SOrthographicCameraInfo m_info;
  };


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
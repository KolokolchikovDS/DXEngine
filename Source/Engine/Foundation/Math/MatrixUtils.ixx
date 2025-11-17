module;
#define XMGLOBALCONST inline constexpr
#include <DirectXMath.h>
export module Engine.Foundation.Math:MatrixUtils;
import :Matrix;
import :Vector;
import :Rotator;
import :Quat;
import :Helper;


export namespace math
{
  [[nodiscard]] CMatrix createTranslationMatrix(const Vec3& offset) noexcept
  {
    return CMatrix{DirectX::XMMatrixTranslation(offset.x(), offset.y(), offset.z())};
  }

  [[nodiscard]] CMatrix createScalingMatrix(const Vec3& scale) noexcept
  {
    return CMatrix{DirectX::XMMatrixScaling(scale.x(), scale.y(), scale.z())};
  }

  [[nodiscard]] CMatrix createRotationMatrixFromRotator(const Rot& rotation) noexcept
  {
    return CMatrix{
        DirectX::XMMatrixRotationRollPitchYaw(
            degToRad(rotation.m_pitch),
            degToRad(rotation.m_yaw),
            degToRad(rotation.m_roll))};
  }

  [[nodiscard]] CMatrix createRotationMatrixFromQuat(const Quat& quat) noexcept
  {
    return CMatrix{DirectX::XMMatrixRotationQuaternion(quat.toSIMD())};
  }

  [[nodiscard]] CMatrix createLookAtMatrix(const Vec3& eyeLocation, const Vec3& forwardVector, const Vec3& upVector) noexcept
  {
    using namespace DirectX;
    return CMatrix{XMMatrixLookAtLH(
        eyeLocation.toSIMD(),
        XMVectorAdd(eyeLocation.toSIMD(), forwardVector.toSIMD()),
        upVector.toSIMD())};
  }

  [[nodiscard]] CMatrix createWorldMatrix(const Vec3& pos, const Quat& rot, const Vec3& scale) noexcept
  {
    return CMatrix{pos.toTranslationMatrix() * rot.toRotationMatrix() * scale.toScaleMatrix()};
  }

  [[nodiscard]] CMatrix createWorldMatrix(const Vec3& pos, const Rot& rot, const Vec3& scale) noexcept
  {
    return CMatrix{pos.toTranslationMatrix()  * Quat{rot}.toRotationMatrix() * scale.toScaleMatrix()};
  }

  [[nodiscard]] CMatrix createWorldMatrixTRS(const Vec3& pos, const Quat& rot, const Vec3& scale) noexcept
  {
    using namespace DirectX;
    return CMatrix{
        XMMatrixAffineTransformation(
            scale.toSIMD(),
            XMVectorZero(),
            rot.toSIMD(),
            pos.toSIMD())
    };
  }

  [[nodiscard]] CMatrix createWorldMatrixTRS(const Vec3& pos, const Rot& rot, const Vec3& scale) noexcept
  {
    using namespace DirectX;
    return CMatrix{
        XMMatrixAffineTransformation(
            scale.toSIMD(),
            XMVectorZero(),
            Quat{rot}.toSIMD(),
            pos.toSIMD())
    };
  }

  [[nodiscard]] CMatrix createLookToMatrix(const Vec3& eye, const Vec3& dir, const Vec3& up) noexcept
  {
    using namespace DirectX;
    return CMatrix{XMMatrixLookToLH(eye.toSIMD(), dir.toSIMD(), up.toSIMD())};
  }

  [[nodiscard]] CMatrix createViewMatrixFromTarget(const Vec3& eye, const Vec3& target, const Vec3& up) noexcept
  {
    using namespace DirectX;
    return CMatrix{XMMatrixLookAtLH(eye.toSIMD(), target.toSIMD(), up.toSIMD())};
  }

  [[nodiscard]] CMatrix createPerspectiveFovLH(float fovYDeg, float aspect, float zn, float zf) noexcept
  {
    using namespace DirectX;
    return CMatrix{XMMatrixPerspectiveFovLH(degToRad(fovYDeg), aspect, zn, zf)};
  }

  [[nodiscard]] CMatrix createOrthoLH(float width, float height, float zn, float zf) noexcept
  {
    using namespace DirectX;
    return CMatrix{XMMatrixOrthographicLH(width, height, zn, zf)};
  }

  [[nodiscard]] CMatrix createRotationAxis(const Vec3& axis, float angleDeg) noexcept
  {
    using namespace DirectX;
    return CMatrix{XMMatrixRotationAxis(axis.toSIMD(), degToRad(angleDeg))};
  }
}
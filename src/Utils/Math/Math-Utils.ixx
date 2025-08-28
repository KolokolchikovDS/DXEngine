module;
#include <DirectXMath.h>

export module MMath:MUtils;
import :MVector;
import :MQuat;


export namespace math
{
  Vec3 rotatedForwardVec(const Quat& rotation) noexcept
  {
    return Vec3::forward().rotateSIMD(rotation);
  }

  Vec3 rotatedBackwardVec(const Quat& rotation) noexcept
  {
    return Vec3::backward().rotateSIMD(rotation);
  }

  Vec3 rotatedRightVec(const Quat& rotation) noexcept
  {
    return Vec3::right().rotateSIMD(rotation);
  }

  Vec3 rotatedLeftVec(const Quat& rotation) noexcept
  {
    return Vec3::left().rotateSIMD(rotation);
  }

  Vec3 rotatedUpVec(const Quat& rotation) noexcept
  {
    return Vec3::up().rotateSIMD(rotation);
  }

  Vec3 rotatedDownVec(const Quat& rotation) noexcept
  {
    return Vec3::down().rotateSIMD(rotation);
  }

  DirectX::XMVECTOR rotatedForwardVecDX(const Quat& rotation) noexcept
  {
    return Vec3::forward().rotateDX(rotation.toSIMD());
  }

  DirectX::XMVECTOR rotatedBackwardVecDX(const Quat& rotation) noexcept
  {
    return Vec3::backward().rotateDX(rotation.toSIMD());
  }

  DirectX::XMVECTOR rotatedRightVecDX(const Quat& rotation) noexcept
  {
    return Vec3::right().rotateDX(rotation.toSIMD());
  }

  DirectX::XMVECTOR rotatedLeftVecDX(const Quat& rotation) noexcept
  {
    return Vec3::left().rotateDX(rotation.toSIMD());
  }

  DirectX::XMVECTOR rotatedUpVecDX(const Quat& rotation) noexcept
  {
    return Vec3::up().rotateDX(rotation.toSIMD());
  }

  DirectX::FXMVECTOR rotatedDownVecDX(const Quat& rotation) noexcept
  {
    return Vec3::down().rotateDX(rotation.toSIMD());
  }

  Quat createQuatFromAxisAngleDegrees(const Vec3& normal, float angleDegrees) noexcept
  {
    return Quat::fromSIMD(DirectX::XMQuaternionRotationNormal(normal.toSIMD(), degreesToRadians(angleDegrees)));
  }

  Quat createQuatFromAxisAngleRadians(const Vec3& normal, float angleRads) noexcept
  {
    return Quat::fromSIMD(DirectX::XMQuaternionRotationNormal(normal.toSIMD(), angleRads));
  }
}
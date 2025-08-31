module;
#include <DirectXMath.h>

export module MMath:MQuatUtils;
import :MQuat;
import :MVectorUtils;

export namespace math
{
  Quat createQuatFromAxisAngleDegrees(const Vec3& normal, float angleDegrees) noexcept
  {
    return Quat::fromSIMD(DirectX::XMQuaternionRotationNormal(normal.toSIMD(), degreesToRadians(angleDegrees)));
  }

  Quat createQuatFromAxisAngleRadians(const Vec3& normal, float angleRads) noexcept
  {
    return Quat::fromSIMD(DirectX::XMQuaternionRotationNormal(normal.toSIMD(), angleRads));
  }
}
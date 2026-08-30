module;
#include "Vector.h"
#include "Quat.h"

export module Engine.Foundation.QuatUtils;
import Engine.Foundation.VectorUtils;

export namespace math
{
  CQuaternion<float> createQuatFromAxisAngleDegrees(const CVector<float, 3>& normal, float angleDegrees) noexcept
  {
    return CQuaternion<float>::fromSIMD(DirectX::XMQuaternionRotationNormal(normal.toSIMD(), degToRad(angleDegrees)));
  }

  CQuaternion<float> createQuatFromAxisAngleRadians(const CVector<float, 3>& normal, float angleRads) noexcept
  {
    return CQuaternion<float>::fromSIMD(DirectX::XMQuaternionRotationNormal(normal.toSIMD(), angleRads));
  }
}
module;
#include "Vector.h"
#include "Quat.h"
#include <Shared/SharedConstants.h>
#include <algorithm>
#include <cmath>

export module Engine.Foundation.QuatUtils;
import Engine.Foundation.VectorUtils;
import Engine.Foundation.CoreTypes;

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

  [[nodiscard]] int16 quantizeQuatComponent(float value) noexcept
  {
    return static_cast<int16>(std::lround(std::clamp(value, -1.0f, 1.0f) * QUATERNION_COMPONENT_SCALE));
  }
}
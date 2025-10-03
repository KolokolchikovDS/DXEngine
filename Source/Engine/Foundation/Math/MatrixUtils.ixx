module;
#include <DirectXMath.h>
export module Engine.Foundation.Math:MatrixUtils;
import :Matrix;
import :Vector;
import :Rotator;
import :Quat;
import :Helper;


export namespace math
{
  CMatrix createTranslationMatrix(const Vec3& offset) noexcept
  {
    return CMatrix{DirectX::XMMatrixTranslation(offset.x(), offset.y(), offset.z())};
  }

  CMatrix createScalingMatrix(const Vec3& scale) noexcept
  {
    return CMatrix{DirectX::XMMatrixScaling(scale.x(), scale.y(), scale.z())};
  }

  CMatrix createRotationMatrixFromRotator(const Rot& rotation) noexcept
  {
    return CMatrix{
        DirectX::XMMatrixRotationRollPitchYaw(
            degreesToRadians(rotation.m_pitch),
            degreesToRadians(rotation.m_yaw),
            degreesToRadians(rotation.m_roll))};
  }

  CMatrix createRotationMatrixFromQuat(const Quat& quat) noexcept
  {
    return CMatrix{DirectX::XMMatrixRotationQuaternion(quat.toSIMD())};
  }

  
  
}
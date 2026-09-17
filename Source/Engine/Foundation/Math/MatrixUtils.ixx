module;
#include "Matrix.h"
#include "Vector.h"
#include "Rotator.h"
#include "Quat.h"
#include "Helper.h"
export module Engine.Foundation.MatrixUtils;


export namespace math
{
  struct WorldTransformDecomposition
  {
    CVector<float, 3> position;
    CQuaternion<float> rotation;
    CVector<float, 3> scale;
  };

  [[nodiscard]] WorldTransformDecomposition decomposeWorldMatrix(const CMatrix& m) noexcept
  {
    using namespace DirectX;
    XMVECTOR scale;
    XMVECTOR rotation;
    XMVECTOR translation;
    XMMatrixDecompose(&scale, &rotation, &translation, m.toSIMD());
    return WorldTransformDecomposition{
        CVector<float, 3>{XMVectorGetX(translation), XMVectorGetY(translation), XMVectorGetZ(translation)},
        CQuaternion<float>::fromSIMD(rotation),
        CVector<float, 3>{XMVectorGetX(scale), XMVectorGetY(scale), XMVectorGetZ(scale)}};
  }

  [[nodiscard]] CVector<float, 3> extractTranslation(const CMatrix& m) noexcept
  {
    return CVector<float, 3>{
        DirectX::XMVectorGetW(m.row0()),
        DirectX::XMVectorGetW(m.row1()),
        DirectX::XMVectorGetW(m.row2())};
  }

  [[nodiscard]] CVector<float, 3> transformPoint(const CMatrix& m, const CVector<float, 3>& point) noexcept
  {
    using namespace DirectX;
    const XMVECTOR transformed = XMVector3TransformCoord(point.toSIMD(), m.toSIMD());
    return CVector<float, 3>{XMVectorGetX(transformed), XMVectorGetY(transformed), XMVectorGetZ(transformed)};
  }

  [[nodiscard]] CMatrix createTranslationMatrix(const CVector<float, 3>& offset) noexcept
  {
    return CMatrix{DirectX::XMMatrixTranslation(offset.x(), offset.y(), offset.z())};
  }

  [[nodiscard]] CMatrix createScalingMatrix(const CVector<float, 3>& scale) noexcept
  {
    return CMatrix{DirectX::XMMatrixScaling(scale.x(), scale.y(), scale.z())};
  }

  [[nodiscard]] CMatrix createRotationMatrixFromRotator(const CRotator<float>& rotation) noexcept
  {
    return CMatrix{
        DirectX::XMMatrixRotationRollPitchYaw(
            degToRad(rotation.m_pitch),
            degToRad(rotation.m_yaw),
            degToRad(rotation.m_roll))};
  }

  [[nodiscard]] CMatrix createRotationMatrixFromQuat(const CQuaternion<float>& quat) noexcept
  {
    return CMatrix{DirectX::XMMatrixRotationQuaternion(quat.toSIMD())};
  }

  [[nodiscard]] CMatrix createLookAtMatrix(const CVector<float, 3>& eyeLocation, const CVector<float, 3>& forwardVector, const CVector<float, 3>& upVector) noexcept
  {
    using namespace DirectX;
    return CMatrix{XMMatrixLookAtLH(
        eyeLocation.toSIMD(),
        XMVectorAdd(eyeLocation.toSIMD(), forwardVector.toSIMD()),
        upVector.toSIMD())};
  }
  
  [[nodiscard]] CMatrix createWorldMatrixTRS(const CVector<float, 3>& pos, const CQuaternion<float>& rot, const CVector<float, 3>& scale) noexcept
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

  [[nodiscard]] CMatrix createWorldMatrixTRS(const CVector<float, 3>& pos, const CRotator<float>& rot, const CVector<float, 3>& scale) noexcept
  {
    using namespace DirectX;
    return CMatrix{
        XMMatrixAffineTransformation(
            scale.toSIMD(),
            XMVectorZero(),
            CQuaternion<float>{rot}.toSIMD(),
            pos.toSIMD())
    };
  }

  [[nodiscard]] CMatrix createLookToMatrix(const CVector<float, 3>& eye, const CVector<float, 3>& dir, const CVector<float, 3>& up) noexcept
  {
    using namespace DirectX;
    return CMatrix{XMMatrixLookToLH(eye.toSIMD(), dir.toSIMD(), up.toSIMD())};
  }

  [[nodiscard]] CMatrix createViewMatrixFromTarget(const CVector<float, 3>& eye, const CVector<float, 3>& target, const CVector<float, 3>& up) noexcept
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

  [[nodiscard]] CMatrix createRotationAxis(const CVector<float, 3>& axis, float angleDeg) noexcept
  {
    using namespace DirectX;
    return CMatrix{XMMatrixRotationAxis(axis.toSIMD(), degToRad(angleDeg))};
  }

  [[nodiscard]] CMatrix createOrthoOffCenterLH(float width, float height) noexcept
  {
    using namespace DirectX;
    return CMatrix{XMMatrixOrthographicOffCenterLH(0.0f, width,  height, 0.0f,  0.0f, 1.0f)};
  }
}
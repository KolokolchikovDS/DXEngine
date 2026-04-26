module;
#include "Vector.h"
#include "Quat.h"

export module Engine.Foundation.Math:VectorUtils;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Random;


export namespace math
{
  CVector<float, 3> rotatedForwardVec(const CQuaternion<float>& rotation) noexcept
  {
    return CVector<float, 3>::forward().rotateSIMD(rotation);
  }

  CVector<float, 3> rotatedBackwardVec(const CQuaternion<float>& rotation) noexcept
  {
    return CVector<float, 3>::backward().rotateSIMD(rotation);
  }

  CVector<float, 3> rotatedRightVec(const CQuaternion<float>& rotation) noexcept
  {
    return CVector<float, 3>::right().rotateSIMD(rotation);
  }

  CVector<float, 3> rotatedLeftVec(const CQuaternion<float>& rotation) noexcept
  {
    return CVector<float, 3>::left().rotateSIMD(rotation);
  }

  CVector<float, 3> rotatedUpVec(const CQuaternion<float>& rotation) noexcept
  {
    return CVector<float, 3>::up().rotateSIMD(rotation);
  }

  CVector<float, 3> rotatedDownVec(const CQuaternion<float>& rotation) noexcept
  {
    return CVector<float, 3>::down().rotateSIMD(rotation);
  }

  DirectX::XMVECTOR rotatedForwardVecDx(const CQuaternion<float>& rotation) noexcept
  {
    return CVector<float, 3>::forward().rotateDX(rotation.toSIMD());
  }

  DirectX::XMVECTOR rotatedBackwardVecDx(const CQuaternion<float>& rotation) noexcept
  {
    return CVector<float, 3>::backward().rotateDX(rotation.toSIMD());
  }

  DirectX::XMVECTOR rotatedRightVecDx(const CQuaternion<float>& rotation) noexcept
  {
    return CVector<float, 3>::right().rotateDX(rotation.toSIMD());
  }

  DirectX::XMVECTOR rotatedLeftVecDx(const CQuaternion<float>& rotation) noexcept
  {
    return CVector<float, 3>::left().rotateDX(rotation.toSIMD());
  }

  DirectX::XMVECTOR rotatedUpVecDx(const CQuaternion<float>& rotation) noexcept
  {
    return CVector<float, 3>::up().rotateDX(rotation.toSIMD());
  }

  DirectX::FXMVECTOR rotatedDownVecDx(const CQuaternion<float>& rotation) noexcept
  {
    return CVector<float, 3>::down().rotateDX(rotation.toSIMD());
  }

  CVector<float, 2> createRandomVec2(float min, float max)
  {
    return CVector<float, 2>(getRandFloat(min, max), getRandFloat(min, max));
  }

  CVector<float, 2> createRandomVec2(float xMin, float xMax, float yMin, float yMax)
  {
    return CVector<float, 2>(getRandFloat(xMin, xMax), getRandFloat(yMin, yMax));
  }

  CVector<int32, 2> createRandomVec2I(int32 min, int32 max)
  {
    return CVector<int32, 2>(getRandInt(min, max), getRandInt(min, max));
  }

  CVector<int32, 2> createRandomVec2I(int32 xMin, int32 xMax, int32 yMin, int32 yMax)
  {
    return CVector<int32, 2>(getRandInt(xMin, xMax), getRandInt(yMin, yMax));
  }

  CVector<double, 2> createRandomVec2D(double min, double max)
  {
    return CVector<double, 2>(getRandDouble(min, max), getRandDouble(min, max));
  }

  CVector<double, 2> createRandomVec2D(double xMin, double xMax, double yMin, double yMax)
  {
    return CVector<double, 2>(getRandDouble(xMin, xMax), getRandDouble(yMin, yMax));
  }

  CVector<float, 3> createRandomVec3(float min, float max)
  {
    return CVector<float, 3>(getRandFloat(min, max), getRandFloat(min, max), getRandFloat(min, max));
  }

  CVector<float, 3> createRandomVec3(float xMin, float xMax, float yMin, float yMax, float zMin, float zMax)
  {
    return CVector<float, 3>(getRandFloat(xMin, xMax), getRandFloat(yMin, yMax), getRandFloat(zMin, zMax));
  }

  CVector<int32, 3> createRandomVec3I(int32 min, int32 max)
  {
    return CVector<int32, 3>(getRandInt(min, max), getRandInt(min, max), getRandInt(min, max));
  }

  CVector<int32, 3> createRandomVec3I(int32 xMin, int32 xMax, int32 yMin, int32 yMax, int32 zMin, int32 zMax)
  {
    return CVector<int32, 3>(getRandInt(xMin, xMax), getRandInt(yMin, yMax), getRandInt(zMin, zMax));
  }

  CVector<double, 3> createRandomVec3D(double min, double max)
  {
    return CVector<double, 3>(getRandDouble(min, max), getRandDouble(min, max), getRandDouble(min, max));
  }

  CVector<double, 3> createRandomVec3D(double xMin, double xMax, double yMin, double yMax, double zMin, double zMax)
  {
    return CVector<double, 3>(getRandDouble(xMin, xMax), getRandDouble(yMin, yMax), getRandDouble(zMin, zMax));
  }

  CVector<float, 4> createRandomVec4(float min, float max)
  {
    return CVector<float, 4>(getRandFloat(min, max), getRandFloat(min, max), getRandFloat(min, max), getRandFloat(min, max));
  }

  CVector<float, 4> createRandomVec4(float xMin, float xMax, float yMin, float yMax, float zMin, float zMax, float wMin, float wMax)
  {
    return CVector<float, 4>(getRandFloat(xMin, xMax), getRandFloat(yMin, yMax), getRandFloat(zMin, zMax), getRandFloat(wMin, wMax));
  }

  CVector<int32, 4> createRandomVec4I(int32 min, int32 max)
  {
    return CVector<int32, 4>(getRandInt(min, max), getRandInt(min, max), getRandInt(min, max), getRandInt(min, max));
  }

  CVector<int32, 4> createRandomVec4I(int32 xMin, int32 xMax, int32 yMin, int32 yMax, int32 zMin, int32 zMax, int32 wMin, int32 wMax)
  {
    return CVector<int32, 4>(getRandInt(xMin, xMax), getRandInt(yMin, yMax), getRandInt(zMin, zMax), getRandInt(wMin, wMax));
  }

  CVector<double, 4> createRandomVec4D(double min, double max)
  {
    return CVector<double, 4>(getRandDouble(min, max), getRandDouble(min, max), getRandDouble(min, max), getRandDouble(min, max));
  }

  CVector<double, 4> createRandomVec4D(
      double xMin,
      double xMax,
      double yMin,
      double yMax,
      double zMin,
      double zMax,
      double wMin,
      double wMax)
  {
    return CVector<double, 4>(getRandDouble(xMin, xMax), getRandDouble(yMin, yMax), getRandDouble(zMin, zMax), getRandDouble(wMin, wMax));
  }

  CRotator<float> createRandomRotator(float min, float max)
  {
    return CRotator<float>{getRandFloat(min, max), getRandFloat(min, max), getRandFloat(min, max)};
  }

  CRotator<float> createRandomRotator(float pitchMin, float pitchMax, float yawMin, float yawMax, float rollMin, float rollMax)
  {
    return CRotator<float>{getRandFloat(pitchMin, pitchMax), getRandFloat(yawMin, yawMax), getRandFloat(rollMin, rollMax)};
  }
}
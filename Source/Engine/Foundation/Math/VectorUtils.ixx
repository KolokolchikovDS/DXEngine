module;
#define XMGLOBALCONST inline constexpr
#include <DirectXMath.h>

export module Engine.Foundation.Math:VectorUtils;
import :Vector;
import :Quat;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Random;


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

  DirectX::XMVECTOR rotatedForwardVecDx(const Quat& rotation) noexcept
  {
    return Vec3::forward().rotateDX(rotation.toSIMD());
  }

  DirectX::XMVECTOR rotatedBackwardVecDx(const Quat& rotation) noexcept
  {
    return Vec3::backward().rotateDX(rotation.toSIMD());
  }

  DirectX::XMVECTOR rotatedRightVecDx(const Quat& rotation) noexcept
  {
    return Vec3::right().rotateDX(rotation.toSIMD());
  }

  DirectX::XMVECTOR rotatedLeftVecDx(const Quat& rotation) noexcept
  {
    return Vec3::left().rotateDX(rotation.toSIMD());
  }

  DirectX::XMVECTOR rotatedUpVecDx(const Quat& rotation) noexcept
  {
    return Vec3::up().rotateDX(rotation.toSIMD());
  }

  DirectX::FXMVECTOR rotatedDownVecDx(const Quat& rotation) noexcept
  {
    return Vec3::down().rotateDX(rotation.toSIMD());
  }

  Vec2 createRandomVec2(float min, float max)
  {
    return Vec2(getRandFloat(min, max), getRandFloat(min, max));
  }

  Vec2 createRandomVec2(float xMin, float xMax, float yMin, float yMax)
  {
    return Vec2(getRandFloat(xMin, xMax), getRandFloat(yMin, yMax));
  }

  Vec2I createRandomVec2I(int32 min, int32 max)
  {
    return Vec2I(getRandInt(min, max), getRandInt(min, max));
  }

  Vec2I createRandomVec2I(int32 xMin, int32 xMax, int32 yMin, int32 yMax)
  {
    return Vec2I(getRandInt(xMin, xMax), getRandInt(yMin, yMax));
  }

  Vec2D createRandomVec2D(double min, double max)
  {
    return Vec2D(getRandDouble(min, max), getRandDouble(min, max));
  }

  Vec2D createRandomVec2D(double xMin, double xMax, double yMin, double yMax)
  {
    return Vec2D(getRandDouble(xMin, xMax), getRandDouble(yMin, yMax));
  }
  
  Vec3 createRandomVec3(float min, float max)
  {
    return Vec3(getRandFloat(min, max), getRandFloat(min, max), getRandFloat(min, max));
  }

  Vec3 createRandomVec3(float xMin, float xMax, float yMin, float yMax, float zMin, float zMax)
  {
    return Vec3(getRandFloat(xMin, xMax), getRandFloat(yMin, yMax), getRandFloat(zMin, zMax));
  }

  Vec3I createRandomVec3I(int32 min, int32 max)
  {
    return Vec3I(getRandInt(min, max), getRandInt(min, max), getRandInt(min, max));
  }

  Vec3I createRandomVec3I(int32 xMin, int32 xMax, int32 yMin, int32 yMax, int32 zMin, int32 zMax)
  {
    return Vec3I(getRandInt(xMin, xMax), getRandInt(yMin, yMax), getRandInt(zMin, zMax));
  }

  Vec3D createRandomVec3D(double min, double max)
  {
    return Vec3D(getRandDouble(min, max), getRandDouble(min, max), getRandDouble(min, max));
  }

  Vec3D createRandomVec3D(double xMin, double xMax, double yMin, double yMax, double zMin, double zMax)
  {
    return Vec3D(getRandDouble(xMin, xMax), getRandDouble(yMin, yMax), getRandDouble(zMin, zMax));
  }
  
  Vec4 createRandomVec4(float min, float max)
  {
    return Vec4(getRandFloat(min, max), getRandFloat(min, max), getRandFloat(min, max), getRandFloat(min, max));
  }

  Vec4 createRandomVec4(float xMin, float xMax, float yMin, float yMax, float zMin, float zMax,  float wMin, float wMax)
  {
    return Vec4(getRandFloat(xMin, xMax), getRandFloat(yMin, yMax), getRandFloat(zMin, zMax), getRandFloat(wMin, wMax));
  }

  Vec4I createRandomVec4I(int32 min, int32 max)
  {
    return Vec4I(getRandInt(min, max), getRandInt(min, max), getRandInt(min, max), getRandInt(min, max));
  }

  Vec4I createRandomVec4I(int32 xMin, int32 xMax, int32 yMin, int32 yMax, int32 zMin, int32 zMax,  int32 wMin, int32 wMax)
  {
    return Vec4I(getRandInt(xMin, xMax), getRandInt(yMin, yMax), getRandInt(zMin, zMax), getRandInt(wMin, wMax));
  }

  Vec4D createRandomVec4D(double min, double max)
  {
    return Vec4D(getRandDouble(min, max), getRandDouble(min, max), getRandDouble(min, max), getRandDouble(min, max));
  }

  Vec4D createRandomVec4D(double xMin, double xMax, double yMin, double yMax, double zMin, double zMax, double wMin, double wMax)
  {
    return Vec4D(getRandDouble(xMin, xMax), getRandDouble(yMin, yMax), getRandDouble(zMin, zMax), getRandDouble(wMin, wMax));
  }

  Rot createRandomRotator(float min, float max)
  {
    return Rot{getRandFloat(min, max), getRandFloat(min, max), getRandFloat(min, max)};
  }

  Rot createRandomRotator(float pitchMin, float pitchMax, float yawMin, float yawMax, float rollMin, float rollMax)
  {
    return Rot{getRandFloat(pitchMin, pitchMax), getRandFloat(yawMin, yawMax), getRandFloat(rollMin, rollMax)};
  }
  
}
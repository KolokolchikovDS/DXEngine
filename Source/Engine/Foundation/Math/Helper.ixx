module;
#define XMGLOBALCONST inline constexpr
#include <DirectXMath.h>
#include <cmath>

export module Engine.Foundation.Math:Helper;


export namespace math
{
  inline constexpr float g_pi         = 3.1415926535897932f;
  inline constexpr double g_doublePi = 3.141592653589793238462643383279502884197169399;

  constexpr float degreesToRadians(float degrees) noexcept
  {
    return degrees * (g_pi / 180.f);
  }

  constexpr double degreesToRadians(double degrees) noexcept
  {
    return degrees * (g_doublePi / 180.0);
  }

  constexpr float radiansToDegrees(float rad) noexcept
  {
    return rad * (180.f / g_pi);
  }

  constexpr double radiansToDegrees(double rad) noexcept
  {
    return rad * (180.0 / g_doublePi);
  }

  template <typename T>
    requires(std::is_floating_point_v<T>)
  constexpr T sqrt(T val) noexcept
  {
    return val * val;
  }

  template <typename T>
    requires std::is_floating_point_v<T>
  T normalizeAngle360(T angle) noexcept
  {
    angle = std::fmod(angle, static_cast<T>(360));
    if (angle < static_cast<T>(0))
      angle += static_cast<T>(360);
    return angle;
  }

  template <typename T>
    requires std::is_floating_point_v<T>
  T normalizeAngle180(T angle) noexcept
  {
    angle = normalizeAngle360(angle);
    if (angle >= static_cast<T>(180))
      angle -= static_cast<T>(360);
    return angle;
  }

  
}
module;
#define XMGLOBALCONST inline constexpr
#include <DirectXMath.h>
#include <cmath>

export module Engine.Foundation.Math:Helper;


export namespace math
{
  inline constexpr float c_pi        = 3.1415926535897932f;
  inline constexpr double c_doublePi = 3.141592653589793238462643383279502884197169399;

  constexpr float degToRad(float degrees) noexcept
  {
    return degrees * (c_pi / 180.f);
  }

  constexpr double degToRad(double degrees) noexcept
  {
    return degrees * (c_doublePi / 180.0);
  }

  constexpr float radToDeg(float rad) noexcept
  {
    return rad * (180.f / c_pi);
  }

  constexpr double radToDeg(double rad) noexcept
  {
    return rad * (180.0 / c_doublePi);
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

  template <typename T>
  constexpr T max(T a, T b)
  {
    return (b < a) ? a : b;
  }

  template <typename T>
  constexpr T min(T a, T b)
  {
    return (a < b) ? a : b;
  }

  template <class T>
  constexpr T clamp(const T x, const T minValue, const T maxValue)
  {
    return max(min(x, maxValue), minValue);
  }
  
}
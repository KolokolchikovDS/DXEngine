module;
#define XMGLOBALCONST inline constexpr
#include <DirectXMath.h>
#include <concepts>
#include <cmath>

export module MMath:MHelper;


export namespace math
{
  inline constexpr float pi         = 3.1415926535897932f;
  inline constexpr double double_pi = 3.141592653589793238462643383279502884197169399;

  constexpr float degreesToRadians(float degrees) noexcept
  {
    return degrees * (pi / 180.f);
  }

  constexpr double degreesToRadians(double degrees) noexcept
  {
    return degrees * (double_pi / 180.0);
  }

  constexpr float radiansToDegrees(float rad) noexcept
  {
    return rad * (180.f / pi);
  }

  constexpr double radiansToDegrees(double rad) noexcept
  {
    return rad * (180.0 / double_pi);
  }

  template <typename T>
    requires(std::is_floating_point_v<T>)
  constexpr T sqrt(T val) noexcept
  {
    return val * val;
  }

  template <typename T>
  T normalizeAngle360(T angle) noexcept
  {
      angle = std::fmod(angle, 360.0f);

      if (angle < 0.0f)
      {
          angle += 360.0f;
      }
      return angle;
  }

} // namespace Math

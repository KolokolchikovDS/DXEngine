module;
#define XMGLOBALCONST inline constexpr
#include <DirectXMath.h>

export module Engine.Foundation.Math:Rotator;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.StringUtils;
import :Helper;
import <string>;
import <tuple>;
import <cassert>;

namespace math
{
  export template <typename T>
    requires(std::is_floating_point_v<T>)
  class CRotator;
}

export using Rot  = math::CRotator<float>;
export using RotD = math::CRotator<double>;

namespace math
{
  template <typename T>
    requires(std::is_floating_point_v<T>)
  class CRotator final
  {
  public:
    T m_pitch;
    T m_yaw;
    T m_roll;

    //================= CTORS =================
    constexpr CRotator() noexcept
      : m_pitch{},
        m_yaw{},
        m_roll{}
    {
    };

    constexpr CRotator(T pitch, T yaw, T roll) noexcept
      : m_pitch{pitch},
        m_yaw{yaw},
        m_roll{roll}
    {
    }

    //================= STANDARD MEMBERS =================
    CRotator(const CRotator&) noexcept = default;
    CRotator(CRotator&&) noexcept      = default;

    CRotator& operator=(const CRotator&)     = default;
    CRotator& operator=(CRotator&&) noexcept = default;

    //================= COMPARE =================
    bool operator==(const CRotator<T>& rhs) const noexcept
    {
      return std::tie(m_pitch, m_yaw, m_roll) == std::tie(rhs.m_pitch, rhs.m_yaw, rhs.m_roll);
    }

    bool operator!=(const CRotator<T>& rhs) const noexcept { return !(*this == rhs); }

    bool isNearEqual(const CRotator<T>& rhs, float epsilon = 1e-4) const noexcept
    {
      return (std::abs(m_pitch - rhs.m_pitch) < epsilon) && (std::abs(m_yaw - rhs.m_yaw) < epsilon) &&
             (std::abs(m_roll - rhs.m_roll) < epsilon);
    }

    //================= OPERATORS =================
    constexpr CRotator<T> operator+(const CRotator<T>& rhs) const noexcept
    {
      return {m_pitch + rhs.m_pitch, m_yaw + rhs.m_yaw, m_roll + rhs.m_roll};
    }

    constexpr CRotator<T>& operator+=(const CRotator<T>& rhs) noexcept
    {
      m_pitch += rhs.m_pitch;
      m_yaw += rhs.m_yaw;
      m_roll += rhs.m_roll;
      return *this;
    }

    constexpr CRotator<T> operator-(const CRotator<T>& rhs) const noexcept
    {
      return {m_pitch - rhs.m_pitch, m_yaw - rhs.m_yaw, m_roll - rhs.m_roll};
    }

    constexpr CRotator<T>& operator-=(const CRotator<T>& rhs) noexcept
    {
      m_pitch -= rhs.m_pitch;
      m_yaw -= rhs.m_yaw;
      m_roll -= rhs.m_roll;
      return *this;
    }

    //================= SCALE OPERATORS =================
    constexpr CRotator<T> operator*(T scale) const noexcept { return {m_pitch * scale, m_yaw * scale, m_roll * scale}; }

    constexpr CRotator<T>& operator*=(T scale) noexcept
    {
      m_pitch *= scale;
      m_yaw *= scale;
      m_roll *= scale;
      return *this;
    }

    constexpr CRotator<T> operator/(T scale) const noexcept
    {
      assert(scale != T{0} && "division by zero");
      return {m_pitch / scale, m_yaw / scale, m_roll / scale};
    }

    constexpr CRotator<T>& operator/=(T scale) noexcept
    {
      assert(scale != T{0} && "division by zero");
      m_pitch /= scale;
      m_yaw /= scale;
      m_roll /= scale;
      return *this;
    }

    // ================= ACCESSORS =================
    T& pitch() noexcept { return m_pitch; };
    const T& pitch() const noexcept { return m_pitch; };
    T& yaw() noexcept { return m_yaw; };
    const T& yaw() const noexcept { return m_yaw; };
    T& roll() noexcept { return m_roll; };
    const T& roll() const noexcept { return m_roll; };

    //================= BASE METHODS =================

    CRotator normalize360() const noexcept { return {normalizeAngle360(m_pitch), normalizeAngle360(m_yaw), normalizeAngle360(m_roll)}; }

    CRotator& normalize360Inplace() noexcept
    {
      m_pitch = normalizeAngle360(m_pitch);
      m_yaw   = normalizeAngle360(m_yaw);
      m_roll  = normalizeAngle360(m_roll);
      return *this;
    }

    CRotator normalize180() const noexcept { return {normalizeAngle180(m_pitch), normalizeAngle180(m_yaw), normalizeAngle180(m_roll)}; }

    FString toString() const
    {
      return FString("Pitch: " + utils::toString(m_pitch)) + " Yaw: " + utils::toString(m_yaw) + " Roll: " + utils::toString(m_roll);
    }

    void resetToZero() noexcept
    {
      m_pitch = static_cast<T>(0);
      m_yaw = static_cast<T>(0);
      m_roll = static_cast<T>(0);
    }

    static Rot zero() noexcept
    {
      return Rot{};
    }
  };
} // namespace math
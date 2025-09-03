module;
#include <DirectXMath.h>

export module Engine.Foundation.Math:Rotator;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.StringUtils;
import :Helper;
import <string>;
import <tuple>;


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

    //================= STANDART MEMBERS =================
    CRotator<T>(const CRotator<T>& rhs) noexcept
      : m_pitch{rhs.m_pitch},
        m_yaw{rhs.m_yaw},
        m_roll{rhs.m_roll}
    {
    }

    CRotator<T>(CRotator<T>&& rhs) noexcept
      : m_pitch{std::exchange(rhs.m_pitch, static_cast<T>(0.0))},
        m_yaw{std::exchange(rhs.m_yaw, static_cast<T>(0.0))},
        m_roll{std::exchange(rhs.m_roll, static_cast<T>(0.0))}
    {
    }

    CRotator<T>& operator=(const CRotator<T>& rhs)
    {
      if (this == &rhs)
        return *this;
      m_pitch = rhs.m_pitch;
      m_yaw   = rhs.m_yaw;
      m_roll  = rhs.m_roll;
      return *this;
    }

    CRotator<T>& operator=(CRotator<T>&& rhs) noexcept
    {
      if (this == &rhs)
        return *this;
      m_pitch = std::exchange(rhs.m_pitch, static_cast<T>(0.0));
      m_yaw   = std::exchange(rhs.m_yaw, static_cast<T>(0.0));
      m_roll  = std::exchange(rhs.m_roll, static_cast<T>(0.0));
      return *this;
    }

    //================= COMPARE =================
    bool operator==(const CRotator<T>& rhs) const noexcept
    {
      return std::tie(m_pitch, m_yaw, m_roll) == std::tie(rhs.m_pitch, rhs.m_yaw, rhs.m_roll);
    }

    bool operator!=(const CRotator<T>& rhs) const noexcept { return !((*this) == rhs); }

    bool isNearEqual(const CRotator<T>& rhs, float epsilon = 1e-4) const noexcept
    {
      return (std::abs(m_pitch - rhs.m_pitch) < epsilon) && (std::abs(m_yaw - rhs.m_yaw) < epsilon)
             && (std::abs(m_roll - rhs.m_roll) < epsilon);
    }

    //================= OPERATORS =================
    constexpr CRotator<T> operator+(const CRotator<T>& rhs) const noexcept
    {
      CRotator<T> res;
      res.m_pitch = m_pitch + rhs.m_pitch;
      res.m_yaw   = m_yaw + rhs.m_yaw;
      res.m_roll  = m_roll + rhs.m_roll;
      return res;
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
      CRotator<T> res;
      res.m_pitch = m_pitch - rhs.m_pitch;
      res.m_yaw   = m_yaw - rhs.m_yaw;
      res.m_roll  = m_roll - rhs.m_roll;
      return res;
    }

    constexpr CRotator<T>& operator-=(const CRotator<T>& rhs) noexcept
    {
      m_pitch -= rhs.m_pitch;
      m_yaw -= rhs.m_yaw;
      m_roll -= rhs.m_roll;
      return *this;
    }

    //================= SCALE OPERATORS =================
    constexpr CRotator<T> operator*(T scale) const noexcept
    {
      CRotator<T> res;
      res.m_pitch = m_pitch * scale;
      res.m_yaw   = m_yaw * scale;
      res.m_roll  = m_roll * scale;
      return res;
    }

    constexpr CRotator<T>& operator*=(T scale) noexcept
    {
      m_pitch *= scale;
      m_yaw *= scale;
      m_roll *= scale;
      return *this;
    }

    constexpr CRotator<T> operator/(T scale) const noexcept
    {
      CRotator<T> res;
      res.m_pitch = m_pitch / scale;
      res.m_yaw   = m_yaw / scale;
      res.m_roll  = m_roll / scale;
      return res;
    }

    constexpr CRotator<T>& operator/=(T scale) noexcept
    {
      m_pitch /= scale;
      m_yaw /= scale;
      m_roll /= scale;
      return *this;
    }

    //================= UNIFORN GETTERS =================
    T& pitch() noexcept { return m_pitch; };
    const T& pitch() const noexcept { return m_pitch; };
    T& yaw() noexcept { return m_yaw; };
    const T& yaw() const noexcept { return m_yaw; };
    T& roll() noexcept { return m_roll; };
    const T& roll() const noexcept { return m_roll; };

    //================= BASE METHODS =================
    CRotator<T> normalize360() const noexcept
    {
      return CRotator<T>(normalizeAngle360(m_pitch), normalizeAngle360(m_yaw), normalizeAngle360(m_roll));
    }

    String toString() const
    {
      return String("Pitch: " + utils::toString(m_pitch)) + " Yaw: " + utils::toString(m_yaw) + " Roll: " + utils::toString(m_roll);
    }
  };
}
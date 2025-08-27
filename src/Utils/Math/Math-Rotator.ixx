module;
#include <DirectXMath.h>

export module Math:Rotator;
import :Helper;
import <string>;
import <tuple>;


#pragma region Exported Interface

namespace math
{
  export template <typename T>
    requires(std::is_floating_point_v<T>)
  class Rotator;
}

export using Rot  = math::Rotator<float>;
export using RotD = math::Rotator<double>;

#pragma endregion Exported Interface


namespace math
{
  template <typename T>
    requires(std::is_floating_point_v<T>)
  class Rotator final
  {
  public:
    T m_pitch;
    T m_yaw;
    T m_roll;

  public:
    //================= CTORS =================
    constexpr Rotator() noexcept
      : m_pitch{},
        m_yaw{},
        m_roll{}
    {
    };

    constexpr Rotator(T pitch, T yaw, T roll) noexcept
      : m_pitch{pitch},
        m_yaw{yaw},
        m_roll{roll}
    {
    }

    //================= STANDART MEMBERS =================
    Rotator<T>(const Rotator<T>& rhs) noexcept
      : m_pitch{rhs.m_pitch},
        m_yaw{rhs.m_yaw},
        m_roll{rhs.m_roll}
    {
    }

    Rotator<T>(Rotator<T>&& rhs) noexcept
      : m_pitch{std::exchange(rhs.m_pitch, static_cast<T>(0.0))},
        m_yaw{std::exchange(rhs.m_yaw, static_cast<T>(0.0))},
        m_roll{std::exchange(rhs.m_roll, static_cast<T>(0.0))}
    {
    }

    Rotator<T>& operator=(const Rotator<T>& rhs)
    {
      if (this == &rhs)
        return *this;
      m_pitch = rhs.m_pitch;
      m_yaw   = rhs.m_yaw;
      m_roll  = rhs.m_roll;
      return *this;
    }

    Rotator<T>& operator=(Rotator<T>&& rhs) noexcept
    {
      if (this == &rhs)
        return *this;
      m_pitch = std::exchange(rhs.m_pitch, static_cast<T>(0.0));
      m_yaw   = std::exchange(rhs.m_yaw, static_cast<T>(0.0));
      m_roll  = std::exchange(rhs.m_roll, static_cast<T>(0.0));
      return *this;
    }

    //================= COMPARE =================
    bool operator==(const Rotator<T>& rhs) const noexcept
    {
      return std::tie(m_pitch, m_yaw, m_roll) == std::tie(rhs.m_pitch, rhs.m_yaw, rhs.m_roll);
    }

    bool operator!=(const Rotator<T>& rhs) const noexcept { return !((*this) == rhs); }

    bool isNearEqual(const Rotator<T>& rhs, float epsilon = 1e-4) const noexcept
    {
      return (std::abs(m_pitch - rhs.m_pitch) < epsilon) && (std::abs(m_yaw - rhs.m_yaw) < epsilon)
             && (std::abs(m_roll - rhs.m_roll) < epsilon);
    }

    //================= OPERATORS =================
    constexpr Rotator<T> operator+(const Rotator<T>& rhs) const noexcept
    {
      Rotator<T> res;
      res.m_pitch = m_pitch + rhs.m_pitch;
      res.m_yaw   = m_yaw + rhs.m_yaw;
      res.m_roll  = m_roll + rhs.m_roll;
      return res;
    }

    constexpr Rotator<T>& operator+=(const Rotator<T>& rhs) noexcept
    {
      m_pitch += rhs.m_pitch;
      m_yaw += rhs.m_yaw;
      m_roll += rhs.m_roll;
      return *this;
    }

    constexpr Rotator<T> operator-(const Rotator<T>& rhs) const noexcept
    {
      Rotator<T> res;
      res.m_pitch = m_pitch - rhs.m_pitch;
      res.m_yaw   = m_yaw - rhs.m_yaw;
      res.m_roll  = m_roll - rhs.m_roll;
      return res;
    }

    constexpr Rotator<T>& operator-=(const Rotator<T>& rhs) noexcept
    {
      m_pitch -= rhs.m_pitch;
      m_yaw -= rhs.m_yaw;
      m_roll -= rhs.m_roll;
      return *this;
    }

    //================= SCALE OPERATORS =================
    constexpr Rotator<T> operator*(T scale) const noexcept
    {
      Rotator<T> res;
      res.m_pitch = m_pitch * scale;
      res.m_yaw   = m_yaw * scale;
      res.m_roll  = m_roll * scale;
      return res;
    }

    constexpr Rotator<T>& operator*=(T scale) noexcept
    {
      m_pitch *= scale;
      m_yaw *= scale;
      m_roll *= scale;
      return *this;
    }

    constexpr Rotator<T> operator/(T scale) const noexcept
    {
      Rotator<T> res;
      res.m_pitch = m_pitch / scale;
      res.m_yaw   = m_yaw / scale;
      res.m_roll  = m_roll / scale;
      return res;
    }

    constexpr Rotator<T>& operator/=(T scale) noexcept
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
    Rotator<T> normalize360() const noexcept
    {
      return Rotator<T>(normalizeAngle360(m_pitch), normalizeAngle360(m_yaw), normalizeAngle360(m_roll));
    }

    std::string toString() const
    {
      return std::string("Pitch: " + std::to_string(m_pitch)) + " Yaw: " + std::to_string(m_yaw) + " Roll: " +
             std::to_string(m_roll);
    }
  }; // class Rotator
} // namespace math
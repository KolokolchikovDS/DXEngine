module;
#define XMGLOBALCONST inline constexpr
#include <DirectXMath.h>

export module Math:Quat;
import :Helper;
import :Rotator;
import <tuple>;
import <string>;


#pragma region Exported Interface

namespace math
{
  export template <typename T>
    requires(std::is_floating_point_v<T>)
  class Quaternion;
}

export using Quat  = math::Quaternion<float>;
export using QuatD = math::Quaternion<double>;

#pragma endregion Exported Interface


namespace math
{
  template <typename T>
    requires(std::is_floating_point_v<T>)
  class Quaternion final
  {
  private:
    T m_x;
    T m_y;
    T m_z;
    T m_w;

  public:
    //================= CTORS =================
    constexpr Quaternion() noexcept
      : m_x{},
        m_y{},
        m_z{},
        m_w{static_cast<T>(1)}
    {
    }

    constexpr Quaternion(T x, T y, T z, T w) noexcept
      : m_x{x},
        m_y{y},
        m_z{z},
        m_w{w}
    {
    }

    Quaternion(T pitch, T yaw, T roll) noexcept
    {
      auto v = DirectX::XMQuaternionRotationRollPitchYaw(
          degreesToRadians(pitch),
          degreesToRadians(yaw),
          degreesToRadians(roll));
      m_x = DirectX::XMVectorGetX(v);
      m_y = DirectX::XMVectorGetY(v);
      m_z = DirectX::XMVectorGetZ(v);
      m_w = DirectX::XMVectorGetW(v);
    }

    constexpr Quaternion(const Rotator<T>& rot) noexcept
      : Quaternion{rot.pitch(), rot.yaw(), rot.roll()}
    {
    }

    //================= STANDART MEMBERS =================
    constexpr Quaternion(const Quaternion& rhs)
      : m_x{rhs.m_x},
        m_y{rhs.m_y},
        m_z{rhs.m_z},
        m_w{rhs.m_w}
    {
    }

    Quaternion(Quaternion&& rhs) noexcept
      : m_x{std::exchange(rhs.m_x, static_cast<T>(0.0))},
        m_y{std::exchange(rhs.m_y, static_cast<T>(0.0))},
        m_z{std::exchange(rhs.m_z, static_cast<T>(0.0))},
        m_w{std::exchange(rhs.m_w, static_cast<T>(0.0))}
    {
    }

    Quaternion& operator=(const Quaternion& rhs)
    {
      m_x = rhs.m_x;
      m_y = rhs.m_y;
      m_z = rhs.m_z;
      m_w = rhs.m_w;
      return *this;
    }

    Quaternion& operator=(Quaternion&& rhs) noexcept
    {
      m_x = std::exchange(rhs.m_x, static_cast<T>(0.0));
      m_y = std::exchange(rhs.m_y, static_cast<T>(0.0));
      m_z = std::exchange(rhs.m_z, static_cast<T>(0.0));
      m_w = std::exchange(rhs.m_w, static_cast<T>(0.0));
      return *this;
    }

    //================= COMPARE =================
    bool operator==(const Quaternion<T>& rhs) const noexcept
    {
      return std::tie(m_x, m_y, m_z, m_w) == std::tie(rhs.m_x, rhs.m_y, rhs.m_z, rhs.m_w);
    }

    bool operator!=(const Quaternion<T>& rhs) const noexcept { return !((*this) == rhs); }

    bool isNearEqual(const Quaternion<T>& rhs, double epsilon = 1e-6) const noexcept
    {
      return (std::abs(m_x - rhs.m_x) < epsilon) && (std::abs(m_y - rhs.m_y) < epsilon)
             && (std::abs(m_z - rhs.m_z) < epsilon) && (std::abs(m_w - rhs.m_w) < epsilon);
    }

    //================= HELPER =================
    static auto fromSIMD(DirectX::FXMVECTOR v) noexcept
    {
      return Quaternion<T>{
          static_cast<T>(DirectX::XMVectorGetX(v)),
          static_cast<T>(DirectX::XMVectorGetY(v)),
          static_cast<T>(DirectX::XMVectorGetZ(v)),
          static_cast<T>(DirectX::XMVectorGetW(v))};
    }

    auto toSIMD() const noexcept
    {
      return DirectX::XMVectorSet(
          static_cast<float>(m_x),
          static_cast<float>(m_y),
          static_cast<float>(m_z),
          static_cast<float>(m_w));
    }

    //================= OPERATORS =================
    Quaternion<T> operator*(const Quaternion<T>& rhs) const noexcept
    {
      auto res = DirectX::XMQuaternionMultiply(toSIMD(), rhs.toSIMD());
      return fromSIMD(res);
    }

    Quaternion<T>& operator*=(const Quaternion<T>& rhs) noexcept
    {
      auto res = DirectX::XMQuaternionMultiply(toSIMD(), rhs.toSIMD());
      *this    = fromSIMD(res);
      return *this;
    }

    constexpr Quaternion<T> operator+(const Quaternion<T>& rhs) const noexcept
    {
      Quaternion<T> res{};
      res.m_x = m_x + rhs.m_x;
      res.m_y = m_y + rhs.m_y;
      res.m_z = m_z + rhs.m_z;
      res.m_w = m_w + rhs.m_w;
      return res;
    }

    constexpr Quaternion<T>& operator+=(const Quaternion<T>& rhs) noexcept
    {
      m_x += rhs.m_x;
      m_y += rhs.m_y;
      m_z += rhs.m_z;
      m_w += rhs.m_w;
      return *this;
    }

    constexpr Quaternion<T> operator-(const Quaternion<T>& rhs) const noexcept
    {
      Quaternion<T> res{};
      res.m_x = m_x - rhs.m_x;
      res.m_y = m_y - rhs.m_y;
      res.m_z = m_z - rhs.m_z;
      res.m_w = m_w - rhs.m_w;
      return res;
    }

    constexpr Quaternion<T>& operator-=(const Quaternion<T>& rhs) noexcept
    {
      m_x -= rhs.m_x;
      m_y -= rhs.m_y;
      m_z -= rhs.m_z;
      m_w -= rhs.m_w;
      return *this;
    }

    //================= UNIFORM GETTERS =================
    T& x() noexcept { return m_x; }
    const T& x() const noexcept { return m_x; }
    T& y() noexcept { return m_y; }
    const T& y() const noexcept { return m_y; }
    T& z() noexcept { return m_z; }
    const T& z() const noexcept { return m_z; }
    T& w() noexcept { return m_w; }
    const T& w() const noexcept { return m_w; }

    //================= METHODS =================
    float dotSIMD(const Quaternion<T>& rhs) const noexcept
    {
      return DirectX::XMVectorGetX(DirectX::XMQuaternionDot(toSIMD(), rhs.toSIMD()));
    }

    Quaternion<T> getInverseSIMD() const noexcept
    {
      auto res = DirectX::XMQuaternionInverse(toSIMD());
      return fromSIMD(res);
    }

    float lengthSIMD() const noexcept { return DirectX::XMVectorGetX(DirectX::XMQuaternionLength(toSIMD())); }

    float lengthSqSIMD() const noexcept { return DirectX::XMVectorGetX(DirectX::XMQuaternionLengthSq(toSIMD())); }

    Quaternion<T> normalizeSIMD() const noexcept
    {
      auto res = DirectX::XMQuaternionNormalize(toSIMD());
      return fromSIMD(res);
    }

    Quaternion<T> slerpSIMD(const Quaternion<T>& rhs, float factor) const noexcept
    {
      auto res = DirectX::XMQuaternionSlerp(toSIMD(), rhs.toSIMD(), factor);
      return fromSIMD(res);
    }

    DirectX::XMMATRIX toRotationMatrix() const noexcept { return DirectX::XMMatrixRotationQuaternion(toSIMD()); }

    std::string toString() const
    {
      return std::string{
                 "X: "} + std::to_string(m_x) + std::string{" Y: "} + std::to_string(m_y) + std::string{" Z: "} +
             std::to_string(m_z) + std::string{" W: "} +
             std::to_string(m_w);
    }
  }; // class Quaternion
} // namespace math
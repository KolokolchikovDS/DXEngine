module;
#define XMGLOBALCONST inline constexpr
#include <DirectXMath.h>
#include <array>
#include <cmath>
#include <concepts>
#include <string>
#include <tuple>


export module Math:Vector;
import :Quat;
import :Helper;

#pragma region Exported Interface
namespace math
{
  export template <typename T>
  concept IsNumeric =
      std::is_arithmetic_v<T> && !std::same_as<T, bool> && !std::same_as<T, char> && !std::same_as<T, char8_t>
      && !std::same_as<T, char16_t> && !std::same_as<T, char32_t> && !std::same_as<T, wchar_t>;

  export template <IsNumeric T, size_t size>
  class Vector;
}
export using Vec2    = math::Vector<float, 2>;
export using Vec3    = math::Vector<float, 3>;
export using Vec4    = math::Vector<float, 4>;
export using Vec2D   = math::Vector<double, 2>;
export using Vec3D   = math::Vector<double, 3>;
export using Vec4D   = math::Vector<double, 4>;
export using Vec2I   = math::Vector<std::int32_t, 2>;
export using Vec3I   = math::Vector<std::int32_t, 3>;
export using Vec4I   = math::Vector<std::int32_t, 4>;
export using Vec2I16 = math::Vector<std::int16_t, 2>;
export using Vec3I16 = math::Vector<std::int16_t, 3>;
export using Vec4I16 = math::Vector<std::int16_t, 4>;
export using Vec2I8  = math::Vector<std::int8_t, 2>;
export using Vec3I8  = math::Vector<std::int8_t, 3>;
export using Vec4I8  = math::Vector<std::int8_t, 4>;
#pragma endregion


namespace math
{
#pragma region Vector Utils
  const std::array<std::string, 4> vectorDebugInfo{"X: ", " Y: ", " Z: ", " W: "};

  // macro to disable the function and impose requirements to vector size
#define REQUIRES_SIZE_EQ(n)                                                                                            \
  template <size_t N = size>                                                                                           \
    requires(N == n)

  // macro to disable the function and impose requirements to vector size
#define REQUIRES_SIZE_GE(n)                                                                                            \
  template <size_t N = size>                                                                                           \
    requires(N >= n)

#define REQUIRES_IS_FLOATING_POINT                                                                                     \
  template <typename U = T>                                                                                            \
    requires std::is_floating_point_v<U>

#define REQUIRES_IS_INTEGRAL                                                                                           \
  template <typename U = T>                                                                                            \
    requires std::is_integral_v<U>
#pragma endregion

  template <IsNumeric T, size_t size>
  class Vector final
  {
  public:
    static_assert(size >= 2 && size <= 4);
    std::array<T, size> m_data;

    //================= CTORS =================
    constexpr Vector() noexcept : m_data{} {}

    REQUIRES_SIZE_EQ(2)
    constexpr Vector(T x, T y) noexcept
    {
      m_data[0] = x;
      m_data[1] = y;
    }

    REQUIRES_SIZE_EQ(3)
    constexpr Vector(T x, T y, T z) noexcept
    {
      m_data[0] = x;
      m_data[1] = y;
      m_data[2] = z;
    }

    REQUIRES_SIZE_EQ(4)
    constexpr Vector(T x, T y, T z, T w) noexcept
    {
      m_data[0] = x;
      m_data[1] = y;
      m_data[2] = z;
      m_data[3] = w;
    }

    //================= STANDART MEMBERS =================
    constexpr Vector<T, size>(const Vector<T, size>& rhs) noexcept
    {
      for (size_t i = 0; i < size; ++i)
      {
        m_data[i] = rhs.m_data[i];
      }
    }

    constexpr Vector<T, size>& operator=(const Vector<T, size>& rhs) noexcept
    {
      if (this == &rhs)
        return *this;

      for (size_t i = 0; i < size; ++i)
      {
        m_data[i] = rhs.m_data[i];
      }
      return *this;
    }

    constexpr Vector<T, size>(Vector<T, size>&& rhs) noexcept
    {
      for (size_t i = 0; i < size; ++i)
      {
        m_data[i] = std::exchange(rhs.m_data[i], {});
      }
    }

    constexpr Vector<T, size>& operator=(Vector<T, size>&& rhs) noexcept
    {
      if (this == &rhs)
        return *this;

      for (size_t i = 0; i < size; ++i)
      {
        m_data[i] = std::exchange(rhs.m_data[i], {});
      }
      return *this;
    }

    //================= COMPARE =================
    bool operator==(const Vector<T, size>& rhs) const noexcept
    {
      for (size_t i = 0; i < size; ++i)
      {
        if (m_data[i] != rhs.m_data[i])
          return false;
      }
      return true;
    }

    bool operator!=(const Vector<T, size>& rhs) const noexcept { return !((*this) == rhs); }

    bool isNearEqual(const Vector<T, size>& rhs, double epsilon = 1e-5) const noexcept
    {
      for (size_t i = 0; i < size; ++i)
      {
        if (std::abs(m_data[i] - rhs.m_data[i]) > epsilon)
        {
          return false;
        }
      }
      return true;
    }

    //================= OPERATORS =================
    constexpr Vector<T, size> operator+(const Vector<T, size>& rhs) const noexcept
    {
      Vector<T, size> res;
      for (size_t i = 0; i < size; ++i)
      {
        res.m_data[i] = m_data[i] + rhs.m_data[i];
      }
      return res;
    }

    constexpr Vector<T, size>& operator+=(const Vector<T, size>& rhs) noexcept
    {
      for (size_t i = 0; i < size; ++i)
      {
        m_data[i] += rhs.m_data[i];
      }
      return *this;
    }

    constexpr Vector<T, size> operator-(const Vector<T, size>& rhs) const noexcept
    {
      Vector<T, size> res;
      for (size_t i = 0; i < size; ++i)
      {
        res.m_data[i] = m_data[i] - rhs.m_data[i];
      }
      return res;
    }

    constexpr Vector<T, size>& operator-=(const Vector<T, size>& rhs) noexcept
    {
      for (size_t i = 0; i < size; ++i)
      {
        m_data[i] -= rhs.m_data[i];
      }
      return *this;
    }

    constexpr Vector<T, size> operator*(const Vector<T, size>& rhs) const noexcept
    {
      Vector<T, size> res;
      for (size_t i = 0; i < size; ++i)
      {
        res.m_data[i] = m_data[i] * rhs.m_data[i];
      }
      return res;
    }

    constexpr Vector<T, size>& operator*=(const Vector<T, size>& rhs) noexcept
    {
      for (size_t i = 0; i < size; ++i)
      {
        m_data[i] *= rhs.m_data[i];
      }
      return *this;
    }

    constexpr Vector<T, size> operator/(const Vector<T, size>& rhs) const noexcept
    {
      Vector<T, size> res{};
      for (size_t i = 0; i < size; ++i)
      {
        if (rhs.m_data[i] == 0)
        {
          assert(false && "divided by zero");
          return res;
        }
        res.m_data[i] = m_data[i] / rhs.m_data[i];
      }
      return res;
    }

    constexpr Vector<T, size>& operator/=(const Vector<T, size>& rhs) noexcept
    {
      for (size_t i = 0; i < size; ++i)
      {
        if (rhs.m_data[i] == 0)
        {
          assert(false && "divided by zero");
          return *this;
        }
        m_data[i] /= rhs.m_data[i];
      }
      return *this;
    }

    REQUIRES_IS_FLOATING_POINT
    constexpr Vector<T, size> operator*(T scale) const noexcept
    {
      if constexpr (size == 2)
      {
        return Vector<T, size>{m_data[0] * scale, m_data[1] * scale};
      }
      else if constexpr (size == 3)
      {
        return Vector<T, size>{m_data[0] * scale, m_data[1] * scale, m_data[2] * scale};
      }
      else if constexpr (size == 4)
      {
        return Vector<T, size>{m_data[0] * scale, m_data[1] * scale, m_data[2] * scale, m_data[3]};
      }
    }

    REQUIRES_IS_FLOATING_POINT
    constexpr Vector<T, size> operator*=(T scale) noexcept
    {
      if constexpr (size == 2)
      {
        m_data[0] *= scale;
        m_data[1] *= scale;
      }
      else if constexpr (size == 3 || size == 4)
      {
        m_data[0] *= scale;
        m_data[1] *= scale;
        m_data[2] *= scale;
      }
      return *this;
    }

    REQUIRES_IS_FLOATING_POINT
    constexpr Vector<T, size> operator/(T scale) const noexcept
    {
      if (scale == static_cast<T>(0))
      {
        assert(false && "divided by zero");
        return Vector<T, size>{};
      }

      if constexpr (size == 2)
      {
        return Vector<T, size>{m_data[0] / scale, m_data[1] / scale};
      }
      else if constexpr (size == 3)
      {
        return Vector<T, size>{m_data[0] / scale, m_data[1] / scale, m_data[2] / scale};
      }
      else if constexpr (size == 4)
      {
        return Vector<T, size>{m_data[0] / scale, m_data[1] / scale, m_data[2] / scale, m_data[3]};
      }
    }

    REQUIRES_IS_FLOATING_POINT
    constexpr Vector<T, size> operator/=(T scale) noexcept
    {
      if (scale == static_cast<T>(0))
      {
        assert(false && "divided by zero");
        return *this;
      }
      else if constexpr (size == 2)
      {
        m_data[0] /= scale;
        m_data[1] /= scale;
      }
      else if constexpr (size == 3 || size == 4)
      {
        m_data[0] /= scale;
        m_data[1] /= scale;
        m_data[2] /= scale;
      }
      return *this;
    }

    REQUIRES_IS_INTEGRAL
    constexpr Vector<float, size> operator*(T scale) const noexcept
    {
      if constexpr (size == 2)
      {
        return Vector<float, size>{static_cast<float>(m_data[0]) / scale, static_cast<float>(m_data[1]) / scale};
      }
      else if constexpr (size == 3)
      {
        return Vector<float, size>{
            static_cast<float>(m_data[0]) / scale,
            static_cast<float>(m_data[1]) / scale,
            static_cast<float>(m_data[2]) / scale};
      }
      else if constexpr (size == 4)
      {
        return Vector<float, size>{
            static_cast<float>(m_data[0]) / scale,
            static_cast<float>(m_data[1]) / scale,
            static_cast<float>(m_data[2]) / scale,
            static_cast<float>(m_data[3])};
      }
    }

    REQUIRES_IS_INTEGRAL
    constexpr Vector<float, size> operator/(T scale) const noexcept
    {
      if (scale == static_cast<T>(0))
      {
        assert(false && "divided by zero");
        return Vector<float, size>{};
      }

      if constexpr (size == 2)
      {
        return Vector<float, size>{static_cast<float>(m_data[0]) / scale, static_cast<float>(m_data[1]) / scale};
      }
      else if constexpr (size == 3)
      {
        return Vector<float, size>{
            static_cast<float>(m_data[0]) / scale,
            static_cast<float>(m_data[1]) / scale,
            static_cast<float>(m_data[2]) / scale};
      }
      else if constexpr (size == 4)
      {
        return Vector<float, size>{
            static_cast<float>(m_data[0]) / scale,
            static_cast<float>(m_data[1]) / scale,
            static_cast<float>(m_data[2]) / scale,
            static_cast<float>(m_data[3])};
      }
    }

    //================= UNIFORM GETTERS =================
    T& x() noexcept { return m_data[0]; }
    const T& x() const noexcept { return m_data[0]; }

    T& y() noexcept { return m_data[1]; }
    const T& y() const noexcept { return m_data[1]; }

    REQUIRES_SIZE_GE(3)
    T& z() noexcept { return m_data[2]; }

    REQUIRES_SIZE_GE(3)
    const T& z() const noexcept { return m_data[2]; }

    REQUIRES_SIZE_EQ(4)
    T& w() noexcept { return m_data[3]; }

    REQUIRES_SIZE_EQ(4)
    const T& w() const noexcept { return m_data[3]; }

    //================= STANDARTS METHODS =================
    auto dot(const Vector<T, size>& rhs) const noexcept
    {
      if constexpr (size == 2)
      {
        return m_data[0] * rhs.m_data[0] + m_data[1] * rhs.m_data[1];
      }
      else if constexpr (size == 3 || size == 4)
      {
        return m_data[0] * rhs.m_data[0] + m_data[1] * rhs.m_data[1] + m_data[2] * rhs.m_data[2];
      }
    }

    REQUIRES_SIZE_GE(3)
    constexpr Vector<T, size> cross(const Vector<T, size>& rhs) const noexcept
    {
      if constexpr (size == 3)
      {
        return Vector<T, size>{
            y() * rhs.z() - z() * rhs.y(),
            z() * rhs.x() - x() * rhs.z(),
            x() * rhs.y() - y() * rhs.x()};
      }
      else if constexpr (size == 4)
      {
        return Vector<T, size>{
            y() * rhs.z() - z() * rhs.y(),
            z() * rhs.x() - x() * rhs.z(),
            x() * rhs.y() - y() * rhs.x(),
            static_cast<T>(0.0f)};
      }
    }

    constexpr auto lengthSq() const noexcept
    {
      if constexpr (size == 2)
      {
        return m_data[0] * m_data[0] + m_data[1] * m_data[1];
      }
      else if constexpr (size == 3 || size == 4)
      {
        return m_data[0] * m_data[0] + m_data[1] * m_data[1] + m_data[2] * m_data[2];
      }
    }

    auto length() const noexcept { return std::sqrt(lengthSq()); }

    REQUIRES_IS_FLOATING_POINT
    constexpr Vector<T, size> normalize() const noexcept
    {
      auto len = length();
      if (len == 0.0)
      {
        assert(false);
        return Vector<T, size>{};
      }

      if constexpr (size == 2)
      {
        return Vector<T, size>{m_data[0] / len, m_data[1] / len};
      }
      else if constexpr (size == 3)
      {
        auto scale = 1 / len;
        return Vector<T, size>{m_data[0] * scale, m_data[1] * scale, m_data[2] * scale};
      }
      else if constexpr (size == 4)
      {
        auto scale = 1 / len;
        return Vector<T, size>{m_data[0] * scale, m_data[1] * scale, m_data[2] * scale, m_data[3]};
      }
    }

    REQUIRES_IS_INTEGRAL
    constexpr Vector<double, size> normalize() const noexcept
    {
      auto len = length();
      if (len == 0.0)
      {
        assert(false);
        return Vector<double, size>{};
      }

      if constexpr (size == 2)
      {
        return Vector<double, size>{static_cast<double>(m_data[0]) / len, static_cast<double>(m_data[1]) / len};
      }
      else if constexpr (size == 3)
      {
        return Vector<double, size>{
            static_cast<double>(m_data[0]) / len,
            static_cast<double>(m_data[1]) / len,
            static_cast<double>(m_data[2]) / len};
      }
      else if constexpr (size == 4)
      {
        return Vector<double, size>{
            static_cast<double>(m_data[0]) / len,
            static_cast<double>(m_data[1]) / len,
            static_cast<double>(m_data[2]) / len,
            static_cast<double>(m_data[3])};
      }
    }

    REQUIRES_SIZE_EQ(3)
    Vector<T, size> normalize2D() const noexcept
    {
      auto xySQ = m_data[0] * m_data[0] + m_data[1] * m_data[1];

      if (xySQ == 1.f)
      {
        if (z() == static_cast<T>(0.0))
        {
          return *this;
        }
        else
        {
          return Vector<T, size>(m_data[0], m_data[1], static_cast<T>(0.0));
        }
      }
      else if (xySQ < 1e-6)
      {
        return zero();
      }

      const auto scale = 1 / std::sqrt(xySQ);
      return Vector<T, 3>(m_data[0] * scale, m_data[1] * scale, static_cast<T>(0.0));
    }

    bool isNormalized(float tolerance = 0.01f) const
    {
      return (std::abs(static_cast<T>(1.0) - lengthSq()) < static_cast<T>(tolerance));
    }

    auto distanceSq(const Vector<T, size>& rhs) const noexcept { return (*this - rhs).lengthSq(); }

    auto distance(const Vector<T, size>& rhs) const noexcept { return (*this - rhs).length(); }

    Vector<T, size> getAbs() const noexcept
    {
      if constexpr (size == 2)
      {
        return Vector<T, 2>{std::abs(m_data[0]), std::abs(m_data[1])};
      }
      else if constexpr (size == 3)
      {
        return Vector<T, 3>{std::abs(m_data[0]), std::abs(m_data[1]), std::abs(m_data[2])};
      }
      else if constexpr (size == 4)
      {
        return Vector<T, 4>{std::abs(m_data[0]), std::abs(m_data[1]), std::abs(m_data[2]), std::abs(m_data[3])};
      }
    }

    //================= SIMD METHODS =================
    auto dotSIMD(const Vector<T, size>& rhs) const noexcept
    {
      if constexpr (size == 2)
      {
        return DirectX::XMVectorGetX(DirectX::XMVector2Dot(toSIMD(), rhs.toSIMD()));
      }
      else if constexpr (size == 3 || size == 4)
      {
        return DirectX::XMVectorGetX(DirectX::XMVector3Dot(toSIMD(), rhs.toSIMD()));
      }
    }

    REQUIRES_SIZE_GE(3)
    Vector<T, size> crossSIMD(const Vector<T, size>& rhs) const noexcept
    {
      auto res = DirectX::XMVector3Cross(toSIMD(), rhs.toSIMD());
      if constexpr (size == 3)
      {
        return fromSIMD(res);
      }
      else if constexpr (size == 4)
      {
        return fromSIMD(res);
      }
    }

    auto lengthSqSIMD() const noexcept
    {
      if constexpr (size == 2)
      {
        return static_cast<T>(DirectX::XMVectorGetX(DirectX::XMVector2LengthSq(toSIMD())));
      }
      else if constexpr (size == 3 || size == 4)
      {
        return static_cast<T>(DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(toSIMD())));
      }
    }

    auto lengthSIMD() const noexcept
    {
      if constexpr (size == 2)
      {
        return DirectX::XMVectorGetX(DirectX::XMVector2Length(toSIMD()));
      }
      else if constexpr (size == 3 || size == 4)
      {
        return DirectX::XMVectorGetX(DirectX::XMVector3Length(toSIMD()));
      }
    }

    auto lengthEstSIMD() const noexcept
    {
      if constexpr (size == 2)
      {
        return DirectX::XMVectorGetX(DirectX::XMVector2LengthEst(toSIMD()));
      }
      else if constexpr (size == 3 || size == 4)
      {
        return DirectX::XMVectorGetX(DirectX::XMVector3LengthEst(toSIMD()));
      }
    }

    REQUIRES_IS_FLOATING_POINT
    Vector<T, size> normalizeSIMD() const noexcept
    {
      if constexpr (size == 2)
      {
        const auto res = DirectX::XMVector2Normalize(toSIMD());
        return fromSIMD(res);
      }

      else if constexpr (size == 3 || size == 4)
      {
        const auto res = DirectX::XMVector3Normalize(toSIMD());
        return fromSIMD(res);
      }
    }

    auto distanceSqSIMD(const Vector<T, size>& rhs) const noexcept { return (*this - rhs).lengthSqSIMD(); }

    auto distanceSIMD(const Vector<T, size>& rhs) const noexcept { return (*this - rhs).lengthSIMD(); }

    REQUIRES_SIZE_GE(3)
    DirectX::XMVECTOR rotateDX(DirectX::FXMVECTOR quat) const noexcept
    {
      return DirectX::XMVector3Rotate(toSIMD(), DirectX::XMQuaternionNormalize(quat));
    }

    REQUIRES_SIZE_GE(3)
    Vector<T, size> rotateSIMD(const Quat& quat) const noexcept { return fromSIMD(rotateDX(quat.toSIMD())); }

    REQUIRES_SIZE_GE(3)
    Vector<T, size> rotateSIMD(const Rot& rot) const noexcept { return fromSIMD(rotateDX(Quat{rot}.toSIMD())); }

    REQUIRES_SIZE_GE(3)
    Vector<T, size> rotateSIMD(float pitch, float yaw, float roll) const noexcept
    {
      return fromSIMD(rotateDX(Quat{pitch, yaw, roll}.toSIMD()));
    }

    REQUIRES_SIZE_GE(3)
    Vector<T, size> rotateNormalSIMD(const Vector<T, size>& normal, float angleDegrees) const noexcept
    {
      auto res = rotateDX(DirectX::XMQuaternionRotationNormal(normal.toSIMD(), degreesToRadians(angleDegrees)));
      return fromSIMD(res);
    }

    REQUIRES_SIZE_GE(3)
    Vector<T, size> inverseRotateSIMD(DirectX::FXMVECTOR quat) const noexcept
    {
      auto res = DirectX::XMVector3InverseRotate(toSIMD(), quat);
      return fromSIMD(res);
    }

    REQUIRES_IS_FLOATING_POINT
    Vector<T, size> lerpSIMD(const Vector<T, size>& rhs, float factor) const noexcept
    {
      auto res = DirectX::XMVectorLerp(toSIMD(), rhs.toSIMD(), factor);
      return fromSIMD(res);
    }

    REQUIRES_IS_FLOATING_POINT
    Vector<T, size> clampLengthSIMD(float min, float max) const noexcept
    {
      if constexpr (size == 2)
      {
        auto res = DirectX::XMVector2ClampLength(toSIMD(), min, max);
        return fromSIMD(res);
      }
      else if constexpr (size == 3 || size == 4)
      {
        auto res = DirectX::XMVector3ClampLength(toSIMD(), min, max);
        return fromSIMD(res);
      }
    }

    REQUIRES_IS_FLOATING_POINT
    Vector<T, size> orthogonal() const noexcept
    {
      if constexpr (size == 2)
      {
        auto res = DirectX::XMVector2Orthogonal(toSIMD());
        return fromSIMD(res);
      }
      else if constexpr (size == 3 || size == 4)
      {
        auto res = DirectX::XMVector3Orthogonal(toSIMD());
        return fromSIMD(res);
      }
    }

    REQUIRES_IS_FLOATING_POINT
    Vector<T, size> reflect(const Vector<T, size>& normal) const noexcept
    {
      if constexpr (size == 2)
      {
        auto res = DirectX::XMVector2Reflect(toSIMD(), normal.toSIMD());
        return fromSIMD(res);
      }
      else if constexpr (size == 3 || size == 4)
      {
        auto res = DirectX::XMVector3Reflect(toSIMD(), normal.toSIMD());
        return fromSIMD(res);
      }
    }

    //================= HELPERS =================
    std::string toString() const
    {
      std::string res{};
      res.reserve(128);
      for (size_t i = 0; i < size; ++i)
      {
        res += vectorDebugInfo[i] + std::to_string(m_data[i]);
      }
      return res;
    }

    REQUIRES_IS_FLOATING_POINT
    Rot toRotator() const noexcept
    {
      Rot r;
      r.yaw() = radiansToDegrees(std::atan2(x(), z()));

      r.pitch() = radiansToDegrees(std::atan2(y(), std::sqrt(z() * z() + x() * x())));

      r.roll() = 0;

      return r;
    }

    REQUIRES_IS_FLOATING_POINT
    Quat toQuat() const noexcept { return Quat{toRotator()}; }

    auto toSIMD() const noexcept
    {
      if constexpr (size == 2)
      {
        return DirectX::XMVectorSet(static_cast<float>(m_data[0]), static_cast<float>(m_data[1]), 0.0f, 0.0f);
      }
      else if constexpr (size == 3)
      {
        return DirectX::XMVectorSet(
            static_cast<float>(m_data[0]),
            static_cast<float>(m_data[1]),
            static_cast<float>(m_data[2]),
            0.0f);
      }
      else if constexpr (size == 4)
      {
        return DirectX::XMVectorSet(
            static_cast<float>(m_data[0]),
            static_cast<float>(m_data[1]),
            static_cast<float>(m_data[2]),
            static_cast<float>(m_data[3]));
      }
    }

    auto fromSIMD(DirectX::FXMVECTOR v) const noexcept
    {
      if constexpr (size == 2)
      {
        return Vector<T, 2>{DirectX::XMVectorGetX(v), DirectX::XMVectorGetY(v)};
      }
      else if constexpr (size == 3)
      {
        return Vector<T, 3>{DirectX::XMVectorGetX(v), DirectX::XMVectorGetY(v), DirectX::XMVectorGetZ(v)};
      }
      else if constexpr (size == 4)
      {
        return Vector<T, 4>{DirectX::XMVectorGetX(v), DirectX::XMVectorGetY(v), DirectX::XMVectorGetZ(v), m_data[0]};
      }
    }

    DirectX::XMMATRIX toTranslationMatrix() const noexcept { return DirectX::XMMatrixTranslationFromVector(toSIMD()); }

    DirectX::XMMATRIX toScaleMatrix() const noexcept { return DirectX::XMMatrixScalingFromVector(toSIMD()); }

    //================= STATICS =================
    static Vector<T, size> zero() noexcept { return Vector<T, size>{}; }

    static Vector<T, size> one() noexcept
    {
      if constexpr (size == 2)
      {
        return Vector<T, 2>{1, 1};
      }
      else if constexpr (size == 3)
      {
        return Vector<T, 3>{1, 1, 1};
      }
      else if constexpr (size == 4)
      {
        return Vector<T, 4>{1, 1, 1, 1};
      }
    }

    REQUIRES_SIZE_EQ(3)
    static Vector<T, size> up() noexcept { return Vector<T, 3>{0, 1, 0}; }

    REQUIRES_SIZE_EQ(3)
    static Vector<T, size> down() noexcept { return Vector<T, 3>{0, -1, 0}; }

    REQUIRES_SIZE_EQ(3)
    static Vector<T, size> forward() noexcept { return Vector<T, 3>{0, 0, 1}; }

    REQUIRES_SIZE_EQ(3)
    static Vector<T, size> backward() noexcept { return Vector<T, 3>{0, 0, -1}; }

    REQUIRES_SIZE_EQ(3)
    static Vector<T, size> right() noexcept { return Vector<T, 3>{1, 0, 0}; }

    REQUIRES_SIZE_EQ(3)
    static Vector<T, size> left() noexcept { return Vector<T, 3>{-1, 0, 0}; }

    REQUIRES_SIZE_EQ(3)
    static Vector<T, size> xAxis() noexcept { return Vector<T, 3>{1, 0, 0}; }

    REQUIRES_SIZE_EQ(3)
    static Vector<T, size> yAxis() noexcept { return Vector<T, 3>{0, 1, 0}; }

    REQUIRES_SIZE_EQ(3)
    static Vector<T, size> zAxis() noexcept { return Vector<T, 3>{0, 0, 1}; }

  }; // class Vector

}; // namespace math
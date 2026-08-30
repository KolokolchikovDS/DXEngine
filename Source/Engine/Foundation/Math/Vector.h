#pragma once
#include "Quat.h"
#include "Matrix.h"

#define XMGLOBALCONST inline constexpr
#include <DirectXMath.h>

#include <array>
#include <String>
#include <concepts>
#include <array>
#include <cmath>


namespace math
{
  template <typename T>
  concept IsNumeric = std::is_arithmetic_v<T> && !std::same_as<T, bool> && !std::same_as<T, char> && !std::same_as<
                        T, char8_t>
                      && !std::same_as<T, char16_t> && !std::same_as<T, char32_t> && !std::same_as<T, wchar_t>;
}

namespace math
{
  // macro to disable the function and impose requirements to vector size
#define REQUIRES_SIZE_EQ(n)                                                                                                                \
  template <size_t N = size>                                                                                                               \
    requires(N == n)

  // macro to disable the function and impose requirements to vector size
#define REQUIRES_SIZE_GE(n)                                                                                                                \
  template <size_t N = size>                                                                                                               \
    requires(N >= n)

#define REQUIRES_IS_FLOATING_POINT                                                                                                         \
  template <typename U = T>                                                                                                                \
    requires std::is_floating_point_v<U>

#define REQUIRES_IS_INTEGRAL                                                                                                               \
  template <typename U = T>                                                                                                                \
    requires std::is_integral_v<U>

  template <IsNumeric T, size_t size>
  class CVector final
  {
  public:
    static_assert(size >= 2 && size <= 4);
    std::array<T, size> m_data;

    //================= CTORS =================
    constexpr CVector() noexcept
      : m_data{}
    {
    }

    REQUIRES_SIZE_EQ(2)
    constexpr CVector(T x, T y) noexcept
    {
      m_data[0] = x;
      m_data[1] = y;
    }

    REQUIRES_SIZE_EQ(3)
    constexpr CVector(T x, T y, T z) noexcept
    {
      m_data[0] = x;
      m_data[1] = y;
      m_data[2] = z;
    }

    REQUIRES_SIZE_EQ(4)
    constexpr CVector(T x, T y, T z, T w) noexcept
    {
      m_data[0] = x;
      m_data[1] = y;
      m_data[2] = z;
      m_data[3] = w;
    }

    //================= STANDART MEMBERS =================
    constexpr CVector<T, size>(const CVector<T, size>& rhs) noexcept
    {
      for (size_t index = 0; index < size; ++index)
        m_data[index]   = rhs.m_data[index];
    }

    constexpr CVector<T, size>& operator=(const CVector<T, size>& rhs) noexcept
    {
      if (this == &rhs)
        return *this;

      for (size_t index = 0; index < size; ++index)
        m_data[index]   = rhs.m_data[index];
      return *this;
    }

    constexpr CVector<T, size>(CVector<T, size>&& rhs) noexcept
    {
      for (size_t index = 0; index < size; ++index)
        m_data[index]   = std::exchange(rhs.m_data[index], {});
    }

    constexpr CVector<T, size>& operator=(CVector<T, size>&& rhs) noexcept
    {
      if (this == &rhs)
        return *this;

      for (size_t index = 0; index < size; ++index)
        m_data[index]   = std::exchange(rhs.m_data[index], {});

      return *this;
    }

    //================= COMPARE =================
    bool operator==(const CVector<T, size>& rhs) const noexcept
    {
      for (size_t index = 0; index < size; ++index)
        if (m_data[index] != rhs.m_data[index])
          return false;
      return true;
    }

    bool operator!=(const CVector<T, size>& rhs) const noexcept { return !((*this) == rhs); }

    bool isNearEqual(const CVector<T, size>& rhs, double epsilon = 1e-6) const noexcept
    {
      for (size_t index = 0; index < size; ++index)
        if (std::abs(m_data[index] - rhs.m_data[index]) > epsilon)
          return false;
      return true;
    }

    //================= OPERATORS =================
    constexpr CVector<T, size> operator+(const CVector<T, size>& rhs) const noexcept
    {
      CVector<T, size> res;
      for (size_t index   = 0; index < size; ++index)
        res.m_data[index] = m_data[index] + rhs.m_data[index];
      return res;
    }

    constexpr CVector<T, size>& operator+=(const CVector<T, size>& rhs) noexcept
    {
      for (size_t index = 0; index < size; ++index)
        m_data[index] += rhs.m_data[index];
      return *this;
    }

    constexpr CVector<T, size> operator-(const CVector<T, size>& rhs) const noexcept
    {
      CVector<T, size> res;
      for (size_t index   = 0; index < size; ++index)
        res.m_data[index] = m_data[index] - rhs.m_data[index];
      return res;
    }

    constexpr CVector<T, size>& operator-=(const CVector<T, size>& rhs) noexcept
    {
      for (size_t index = 0; index < size; ++index)
        m_data[index] -= rhs.m_data[index];
      return *this;
    }

    constexpr CVector<T, size> operator*(const CVector<T, size>& rhs) const noexcept
    {
      CVector<T, size> res;
      for (size_t index   = 0; index < size; ++index)
        res.m_data[index] = m_data[index] * rhs.m_data[index];
      return res;
    }

    constexpr CVector<T, size>& operator*=(const CVector<T, size>& rhs) noexcept
    {
      for (size_t index = 0; index < size; ++index)
        m_data[index] *= rhs.m_data[index];
      return *this;
    }

    CVector<T, size> operator*(const CMatrix& m) const noexcept
    {
      using namespace DirectX;
      if constexpr (size == 2)
        return fromSIMD(XMVector2Transform(toSIMD(), m.toSIMD()));
      else if constexpr (size == 3)
        return fromSIMD(XMVector3Transform(toSIMD(), m.toSIMD()));
      else  
        return fromSIMD(XMVector4Transform(toSIMD(), m.toSIMD()));
    }

    constexpr CVector<T, size> operator/(const CVector<T, size>& rhs) const noexcept
    {
      CVector<T, size> res{};
      for (size_t index = 0; index < size; ++index)
      {
        if (rhs.m_data[index] == 0)
          return res;
        res.m_data[index] = m_data[index] / rhs.m_data[index];
      }
      return res;
    }

    constexpr CVector<T, size>& operator/=(const CVector<T, size>& rhs) noexcept
    {
      for (size_t index = 0; index < size; ++index)
      {
        if (rhs.m_data[index] == 0)
          return *this;
        m_data[index] /= rhs.m_data[index];
      }
      return *this;
    }

    REQUIRES_IS_FLOATING_POINT
    constexpr CVector<T, size> operator*(T scale) const noexcept
    {
      CVector result{};
      for (size_t index = 0; index < size; ++index)
        result.m_data[index] = m_data[index] * scale;
      return result;
    }

    REQUIRES_IS_FLOATING_POINT
    constexpr CVector<T, size> operator*=(T scale) noexcept
    {
      for (size_t index = 0; index < size; ++index)
        m_data[index] *= scale;
      return *this;
    }

    REQUIRES_IS_FLOATING_POINT
    constexpr CVector<T, size> operator/(T scale) const noexcept
    {
      if (scale == static_cast<T>(0))
        return CVector<T, size>{};

      CVector result{};
      for (size_t index = 0; index < size; ++index)
        result.m_data[index] = m_data[index] / scale;
      return result;
    }

    REQUIRES_IS_FLOATING_POINT
    constexpr CVector<T, size> operator/=(T scale) noexcept
    {
      if (scale == static_cast<T>(0))
        return *this;

      for (size_t index = 0; index < size; ++index)
        m_data[index] /= scale;
      return *this;
    }

    REQUIRES_IS_INTEGRAL
    constexpr CVector<float, size> operator*(T scale) const noexcept
    {
      CVector<float, size> res{};
      for (size_t index   = 0; index < size; ++index)
        res.m_data[index] = static_cast<float>(m_data[index]) * static_cast<float>(scale);
      return res;
    }

    REQUIRES_IS_INTEGRAL
    constexpr CVector<float, size> operator/(T scale) const noexcept
    {
      if (scale == static_cast<T>(0))
        return CVector<float, size>{};

      CVector<float, size> res{};
      for (size_t index   = 0; index < size; ++index)
        res.m_data[index] = static_cast<float>(m_data[index]) / static_cast<float>(scale);
      return res;
    }

    // ================= ACCESSORS =================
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
    auto dot(const CVector<T, size>& rhs) const noexcept
    {
      using result = decltype(m_data[0] * rhs.m_data[0]);
      result acc   = result{};
      for (size_t index = 0; index < size; ++index)
        acc += m_data[index] * rhs.m_data[index];
      return acc;
    }

    REQUIRES_SIZE_GE(3)
    constexpr CVector<T, size> cross(const CVector<T, size>& rhs) const noexcept
    {
      if constexpr (size == 3)
        return CVector<T, size>{y() * rhs.z() - z() * rhs.y(), z() * rhs.x() - x() * rhs.z(),
                                x() * rhs.y() - y() * rhs.x()};
      else if constexpr (size == 4)
        return CVector<T, size>{
            y() * rhs.z() - z() * rhs.y(),
            z() * rhs.x() - x() * rhs.z(),
            x() * rhs.y() - y() * rhs.x(),
            static_cast<T>(0.0f)};
    }

    constexpr auto lengthSq() const noexcept
    {
      using result = decltype(m_data[0] * m_data[0]);
      result acc   = result{};
      for (size_t index = 0; index < size; ++index)
        acc += m_data[index] * m_data[index];
      return acc;
    }

    auto length() const noexcept { return std::sqrt(lengthSq()); }

    REQUIRES_IS_FLOATING_POINT
    constexpr CVector<T, size> normalize() const noexcept
    {
      auto len = length();
      if (len == 0.0)
        return CVector<T, size>{};

      if constexpr (size == 2)
        return CVector<T, size>{m_data[0] / len, m_data[1] / len};
      else if constexpr (size == 3)
      {
        auto scale = 1 / len;
        return CVector<T, size>{m_data[0] * scale, m_data[1] * scale, m_data[2] * scale};
      }
      else if constexpr (size == 4)
      {
        auto scale = 1 / len;
        return CVector<T, size>{m_data[0] * scale, m_data[1] * scale, m_data[2] * scale, m_data[3] * scale};
      }
    }

    REQUIRES_IS_INTEGRAL
    constexpr CVector<double, size> normalize() const noexcept
    {
      auto len = length();
      if (len == 0.0)
        return CVector<double, size>{};

      if constexpr (size == 2)
        return CVector<double, size>{static_cast<double>(m_data[0]) / len, static_cast<double>(m_data[1]) / len};
      else if constexpr (size == 3)
      {
        return CVector<double, size>{
            static_cast<double>(m_data[0]) / len,
            static_cast<double>(m_data[1]) / len,
            static_cast<double>(m_data[2]) / len};
      }
      else if constexpr (size == 4)
      {
        return CVector<double, size>{
            static_cast<double>(m_data[0]) / len,
            static_cast<double>(m_data[1]) / len,
            static_cast<double>(m_data[2]) / len,
            static_cast<double>(m_data[3])};
      }
    }

    REQUIRES_SIZE_EQ(3)
    CVector<T, size> normalize2D() const noexcept
    {
      auto xySQ = m_data[0] * m_data[0] + m_data[1] * m_data[1];
      if (xySQ == 1.f)
      {
        if (z() == static_cast<T>(0.0))
          return *this;
        else
          return CVector<T, size>(m_data[0], m_data[1], static_cast<T>(0.0));
      }
      else if (xySQ < 1e-6)
        return zero();

      const auto scale = 1 / std::sqrt(xySQ);
      return CVector<T, 3>(m_data[0] * scale, m_data[1] * scale, static_cast<T>(0.0));
    }

    bool isNormalized(float tolerance = 0.01f) const
    {
      return (std::abs(static_cast<T>(1.0) - lengthSq()) < static_cast<T>(tolerance));
    }

    auto distanceSq(const CVector<T, size>& rhs) const noexcept { return (*this - rhs).lengthSq(); }

    auto distance(const CVector<T, size>& rhs) const noexcept { return (*this - rhs).length(); }

    CVector<T, size> getAbs() const noexcept
    {
      if constexpr (size == 2)
        return CVector<T, 2>{std::abs(m_data[0]), std::abs(m_data[1])};
      else if constexpr (size == 3)
        return CVector<T, 3>{std::abs(m_data[0]), std::abs(m_data[1]), std::abs(m_data[2])};
      else if constexpr (size == 4)
        return CVector<T, 4>{std::abs(m_data[0]), std::abs(m_data[1]), std::abs(m_data[2]), std::abs(m_data[3])};
    }

    //================= SIMD METHODS =================
    auto dotSIMD(const CVector<T, size>& rhs) const noexcept
    {
      if constexpr (size == 2)
        return DirectX::XMVectorGetX(DirectX::XMVector2Dot(toSIMD(), rhs.toSIMD()));
      else if constexpr (size == 3)
        return DirectX::XMVectorGetX(DirectX::XMVector3Dot(toSIMD(), rhs.toSIMD()));
      else
        return DirectX::XMVectorGetX(DirectX::XMVector4Dot(toSIMD(), rhs.toSIMD()));
    }

    REQUIRES_SIZE_GE(3)
    CVector<T, size> crossSIMD(const CVector<T, size>& rhs) const noexcept
    {
      return fromSIMD(DirectX::XMVector3Cross(toSIMD(), rhs.toSIMD()));
    }

    auto lengthSqSIMD() const noexcept
    {
      if constexpr (size == 2)
        return static_cast<T>(DirectX::XMVectorGetX(DirectX::XMVector2LengthSq(toSIMD())));
      else if constexpr (size == 3)
        return static_cast<T>(DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(toSIMD())));
      else
        return static_cast<T>(DirectX::XMVectorGetX(DirectX::XMVector4LengthSq(toSIMD())));
    }

    auto lengthSIMD() const noexcept
    {
      if constexpr (size == 2)
        return DirectX::XMVectorGetX(DirectX::XMVector2Length(toSIMD()));
      else if constexpr (size == 3)
        return DirectX::XMVectorGetX(DirectX::XMVector3Length(toSIMD()));
      else
        return DirectX::XMVectorGetX(DirectX::XMVector4Length(toSIMD()));
    }

    auto lengthEstSIMD() const noexcept
    {
      if constexpr (size == 2)
        return DirectX::XMVectorGetX(DirectX::XMVector2LengthEst(toSIMD()));
      else if constexpr (size == 3)
        return DirectX::XMVectorGetX(DirectX::XMVector3LengthEst(toSIMD()));
      else
        return DirectX::XMVectorGetX(DirectX::XMVector4LengthEst(toSIMD()));
    }

    REQUIRES_IS_FLOATING_POINT
    CVector<T, size> normalizeSIMD() const noexcept
    {
      if constexpr (size == 2)
        return fromSIMD(DirectX::XMVector2Normalize(toSIMD()));
      else if constexpr (size == 3)
        return fromSIMD(DirectX::XMVector3Normalize(toSIMD()));
      else
        return fromSIMD(DirectX::XMVector4Normalize(toSIMD()));
    }

    auto distanceSqSIMD(const CVector<T, size>& rhs) const noexcept { return (*this - rhs).lengthSqSIMD(); }

    auto distanceSIMD(const CVector<T, size>& rhs) const noexcept { return (*this - rhs).lengthSIMD(); }

    REQUIRES_SIZE_GE(3)
    DirectX::XMVECTOR rotateDX(DirectX::FXMVECTOR quat) const noexcept
    {
      return DirectX::XMVector3Rotate(toSIMD(), DirectX::XMQuaternionNormalize(quat));
    }

    REQUIRES_SIZE_GE(3)
    CVector<T, size> rotateSIMD(const CQuaternion<float>& quat) const noexcept { return fromSIMD(rotateDX(quat.toSIMD())); }

    REQUIRES_SIZE_GE(3)
    CVector<T, size> rotateSIMD(const CRotator<float>& rot) const noexcept { return fromSIMD(rotateDX(CQuaternion<float>{rot}.toSIMD())); }

    REQUIRES_SIZE_GE(3)
    CVector<T, size> rotateSIMD(float pitch, float yaw, float roll) const noexcept
    {
      return fromSIMD(rotateDX(CQuaternion<float>{pitch, yaw, roll}.toSIMD()));
    }

    REQUIRES_SIZE_GE(3)
    CVector<T, size> rotateNormalSIMD(const CVector<T, size>& normal, float angleDegrees) const noexcept
    {
      auto res = rotateDX(DirectX::XMQuaternionRotationNormal(normal.toSIMD(), degToRad(angleDegrees)));
      return fromSIMD(res);
    }

    REQUIRES_SIZE_GE(3)
    CVector<T, size> inverseRotateSIMD(DirectX::FXMVECTOR quat) const noexcept
    {
      auto res = DirectX::XMVector3InverseRotate(toSIMD(), quat);
      return fromSIMD(res);
    }

    REQUIRES_IS_FLOATING_POINT
    CVector<T, size> lerpSIMD(const CVector<T, size>& rhs, float factor) const noexcept
    {
      auto res = DirectX::XMVectorLerp(toSIMD(), rhs.toSIMD(), factor);
      return fromSIMD(res);
    }

    REQUIRES_IS_FLOATING_POINT
    CVector<T, size> clampLengthSIMD(float min, float max) const noexcept
    {
      if constexpr (size == 2)
        return fromSIMD(DirectX::XMVector2ClampLength(toSIMD(), min, max));
      else if constexpr (size == 3)
        return fromSIMD(DirectX::XMVector3ClampLength(toSIMD(), min, max));
      else
        return fromSIMD(DirectX::XMVector4ClampLength(toSIMD(), min, max));
    }

    REQUIRES_IS_FLOATING_POINT
    CVector<T, size> orthogonal() const noexcept
    {
      if constexpr (size == 2)
        return fromSIMD(DirectX::XMVector2Orthogonal(toSIMD()));
      else if constexpr (size == 3)
        return fromSIMD(DirectX::XMVector3Orthogonal(toSIMD()));
      else
        return fromSIMD(DirectX::XMVector4Orthogonal(toSIMD()));
    }

    REQUIRES_IS_FLOATING_POINT
    CVector<T, size> reflect(const CVector<T, size>& normal) const noexcept
    {
      if constexpr (size == 2)
        return fromSIMD(DirectX::XMVector2Reflect(toSIMD(), normal.toSIMD()));
      else if constexpr (size == 3)
        return fromSIMD(DirectX::XMVector3Reflect(toSIMD(), normal.toSIMD()));
      else
        return fromSIMD(DirectX::XMVector4Reflect(toSIMD(), normal.toSIMD()));
    }

    //================= HELPERS =================
    REQUIRES_IS_FLOATING_POINT
    CRotator<float> toRotator() const noexcept
    {
      CRotator<float> result;
      result.yaw()   = radToDeg(std::atan2(x(), z()));
      result.pitch() = radToDeg(std::atan2(y(), std::sqrt(z() * z() + x() * x())));
      result.roll()  = 0;
      return result;
    }

    REQUIRES_IS_FLOATING_POINT
    CQuaternion<float> toQuat() const noexcept { return CQuaternion<float>{toRotator()}; }

    auto toSIMD() const noexcept
    {
      if constexpr (size == 2)
        return DirectX::XMVectorSet(static_cast<float>(m_data[0]), static_cast<float>(m_data[1]), 0.0f, 0.0f);
      else if constexpr (size == 3)
        return DirectX::XMVectorSet(
            static_cast<float>(m_data[0]),
            static_cast<float>(m_data[1]),
            static_cast<float>(m_data[2]),
            0.0f);
      else if constexpr (size == 4)
        return DirectX::XMVectorSet(
            static_cast<float>(m_data[0]),
            static_cast<float>(m_data[1]),
            static_cast<float>(m_data[2]),
            static_cast<float>(m_data[3]));
    }

    auto fromSIMD(DirectX::FXMVECTOR v) const noexcept
    {
      if constexpr (size == 2)
        return CVector<T, 2>{DirectX::XMVectorGetX(v), DirectX::XMVectorGetY(v)};
      else if constexpr (size == 3)
        return CVector<T, 3>{DirectX::XMVectorGetX(v), DirectX::XMVectorGetY(v), DirectX::XMVectorGetZ(v)};
      else if constexpr (size == 4)
        return CVector<T, 4>{DirectX::XMVectorGetX(v), DirectX::XMVectorGetY(v),
                             DirectX::XMVectorGetZ(v), DirectX::XMVectorGetW(v)};
    }

    CMatrix toTranslationMatrix() const noexcept { return CMatrix{DirectX::XMMatrixTranslationFromVector(toSIMD())}; }

    CMatrix toScaleMatrix() const noexcept { return CMatrix{DirectX::XMMatrixScalingFromVector(toSIMD())}; }

    void resetToZero()
    {
      for (size_t index = 0; index < size; ++index)
        m_data[index]   = static_cast<T>(0);
    }

    void resetToIdentity()
    {
      for (size_t index = 0; index < size; ++index)
        m_data[index]   = static_cast<T>(1);
    }


    REQUIRES_SIZE_EQ(2)
    CVector<T, size> perpendicularProduct() const noexcept
    {
      return CVector<T, size>{y(), -x()};
    }

    //================= STATICS =================
    static CVector<T, size> zero() noexcept { return CVector<T, size>{}; }

    static CVector<T, size> one() noexcept
    {
      if constexpr (size == 2)
        return CVector<T, 2>{1, 1};
      else if constexpr (size == 3)
        return CVector<T, 3>{1, 1, 1};
      else if constexpr (size == 4)
        return CVector<T, 4>{1, 1, 1, 1};
    }

    REQUIRES_SIZE_EQ(3)
    static CVector<T, size> up() noexcept { return CVector<T, 3>{0, 1, 0}; }

    REQUIRES_SIZE_EQ(3)
    static CVector<T, size> down() noexcept { return CVector<T, 3>{0, -1, 0}; }

    REQUIRES_SIZE_EQ(3)
    static CVector<T, size> forward() noexcept { return CVector<T, 3>{0, 0, 1}; }

    REQUIRES_SIZE_EQ(3)
    static CVector<T, size> backward() noexcept { return CVector<T, 3>{0, 0, -1}; }

    REQUIRES_SIZE_EQ(3)
    static CVector<T, size> right() noexcept { return CVector<T, 3>{1, 0, 0}; }

    REQUIRES_SIZE_EQ(3)
    static CVector<T, size> left() noexcept { return CVector<T, 3>{-1, 0, 0}; }

    REQUIRES_SIZE_EQ(3)
    static CVector<T, size> xAxis() noexcept { return CVector<T, 3>{1, 0, 0}; }

    REQUIRES_SIZE_EQ(3)
    static CVector<T, size> yAxis() noexcept { return CVector<T, 3>{0, 1, 0}; }

    REQUIRES_SIZE_EQ(3)
    static CVector<T, size> zAxis() noexcept { return CVector<T, 3>{0, 0, 1}; }
  };
}
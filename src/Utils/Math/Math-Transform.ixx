module;
#define XMGLOBALCONST inline constexpr
#include <DirectXMath.h>

export module MMath:MTransform;
import :MHelper;
import :MUtils;
import :MVector;
import :MQuat;
import <tuple>;
import <string>;


namespace math
{
  export class CTransform;
}

export using Trans = math::CTransform;


namespace math
{
  class CTransform final
  {
    Vec3 m_location;
    Vec3 m_scale;
    Quat m_rotation;

  public:
    //================= CTORS =================
    CTransform() noexcept
      : m_location{},
        m_scale{Vec3::one()},
        m_rotation{}
    {
    }

    CTransform(Vec3 location) noexcept
      : m_location{location},
        m_scale{Vec3::one()},
        m_rotation{}
    {
    }

    CTransform(Vec3 location, Quat rotation) noexcept
      : m_location{location},
        m_scale{Vec3::one()},
        m_rotation{rotation}
    {
    }

    CTransform(Vec3 location, Quat rotation, Vec3 scale) noexcept
      : m_location{location},
        m_rotation{rotation},
        m_scale{scale}
    {
    }

    //================= STANDART MEMBERS =================
    CTransform(const CTransform& rhs) noexcept
      : m_location{rhs.m_location},
        m_scale{rhs.m_scale},
        m_rotation{rhs.m_rotation}
    {
    }

    CTransform& operator=(const CTransform& rhs) noexcept
    {
      m_location = rhs.m_location;
      m_rotation = rhs.m_rotation;
      m_scale    = rhs.m_scale;
      return *this;
    }

    CTransform(CTransform&& rhs) noexcept
      : m_location(std::exchange(rhs.m_location, Vec3{})),
        m_scale(std::exchange(rhs.m_scale, Vec3{})),
        m_rotation(std::exchange(rhs.m_rotation, Quat{}))
    {
    }

    CTransform& operator=(CTransform&& rhs) noexcept
    {
      m_location = std::exchange(rhs.m_location, Vec3{});
      m_rotation = std::exchange(rhs.m_rotation, Quat{});
      m_scale    = std::exchange(rhs.m_scale, Vec3{});
      return *this;
    }

    //================= COMPARE =================
    bool operator==(const CTransform& rhs) const noexcept
    {
      return std::tie(m_location, m_scale, m_rotation) == std::tie(rhs.m_location, rhs.m_scale, rhs.m_rotation);
    }

    bool operator!=(const CTransform& rhs) const noexcept { return !((*this) == rhs); }

    bool isNearEqual(const CTransform& rhs, float epsilon = 1e-4) const noexcept
    {
      return m_location.isNearEqual(rhs.m_location, epsilon) && m_scale.isNearEqual(rhs.m_scale, epsilon)
             && m_rotation.isNearEqual(rhs.m_rotation, epsilon);
    }

    //================= UNIFORM GETTERS =================
    Vec3& location() noexcept { return m_location; }
    const Vec3& location() const noexcept { return m_location; }
    Quat& rotation() noexcept { return m_rotation; }
    const Quat& rotation() const noexcept { return m_rotation; }
    Vec3& scale() noexcept { return m_scale; }
    const Vec3& scale() const noexcept { return m_scale; }

    //================= METHODS =================
    Vec3 forwardVector() const noexcept { return math::rotatedForwardVec(m_rotation); }
    Vec3 bacwardVector() const noexcept { return math::rotatedBackwardVec(m_rotation); }
    Vec3 rightVector() const noexcept { return math::rotatedRightVec(m_rotation); }
    Vec3 leftVector() const noexcept { return math::rotatedLeftVec(m_rotation); }
    Vec3 upVector() const noexcept { return math::rotatedUpVec(m_rotation); }
    Vec3 downVector() const noexcept { return math::rotatedDownVec(m_rotation); }

    DirectX::XMMATRIX worldMatrix() const noexcept
    {
      return m_scale.toScaleMatrix() * m_rotation.toRotationMatrix() * m_location.toTranslationMatrix();
    }

    DirectX::XMMATRIX lookAtMatrix() const noexcept
    {
      return DirectX::XMMatrixLookAtLH(
          m_location.toSIMD(),
          DirectX::XMVectorAdd(m_location.toSIMD(), math::rotatedForwardVecDX(m_rotation)),
          math::rotatedUpVecDX(m_rotation));
    }

    void reset() noexcept
    {
      m_location = Vec3{};
      m_scale    = Vec3::one();
      m_rotation = Quat{};
    }

    std::string toString() const
    {
      return std::string("Location: ") + m_location.toString() + std::string{"\nRotation: "} + m_rotation.toString() +
             std::string{"\nScale: "} + m_scale.toString();
    }
  }; // class Transform
} // namespace math
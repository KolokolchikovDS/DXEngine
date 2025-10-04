module;
#define XMGLOBALCONST inline constexpr
#include <DirectXMath.h>

export module Engine.Foundation.Math:Transform;
import Engine.Foundation.CoreTypes;
import :Helper;
import :VectorUtils;
import :Vector;
import :Quat;
import :Matrix;
import :MatrixUtils;
import <tuple>;
import <string>;


namespace math
{
  export class CTransform;
}

export using Transform = math::CTransform;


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

    explicit CTransform(const Vec3& location) noexcept
      : m_location{location},
        m_scale{Vec3::one()},
        m_rotation{}
    {
    }

   explicit CTransform(const Vec3& location, const Quat& rotation) noexcept
      : m_location{location},
        m_scale{Vec3::one()},
        m_rotation{rotation}
    {
    }

    explicit CTransform(const Vec3& location, const Quat& rotation, const Vec3& scale) noexcept
      : m_location{location},
        m_scale{scale},
        m_rotation{rotation}
    {
    }

    explicit CTransform(const CMatrix& matrix) noexcept
    {
      using namespace DirectX;
      XMVECTOR translation;
      XMVECTOR rotation;
      XMVECTOR scale;
      XMMatrixDecompose(&scale, &rotation,  &translation, matrix.native());
      m_location = Vec3{XMVectorGetX(translation), XMVectorGetY(translation), XMVectorGetZ(translation)};
      m_rotation = Quat::fromSIMD(rotation);
      m_scale = Vec3{XMVectorGetX(scale), XMVectorGetY(scale), XMVectorGetZ(scale)};
    }

    // ================= STANDARD MEMBERS =================
    CTransform(const CTransform&) noexcept            = default;
    CTransform& operator=(const CTransform&) noexcept = default;
    CTransform(CTransform&&) noexcept                 = default;
    CTransform& operator=(CTransform&&) noexcept      = default;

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

    // ================= ACCESSORS =================
    void setLocation(const Vec3& loc) noexcept { m_location = loc; }
    const Vec3& getLocation() const noexcept { return m_location; }
    void setRotation(const Quat& rot) noexcept { m_rotation = rot; }
    const Quat& getRotation() const noexcept { return m_rotation; }
    void setScale(const Vec3& scale) noexcept { m_scale = scale; }
    const Vec3& getScale() const noexcept { return m_scale; }

    //================= METHODS =================
    Vec3 forwardVector() const noexcept { return math::rotatedForwardVec(m_rotation); }
    Vec3 backwardVector() const noexcept { return math::rotatedBackwardVec(m_rotation); }
    Vec3 rightVector() const noexcept { return math::rotatedRightVec(m_rotation); }
    Vec3 leftVector() const noexcept { return math::rotatedLeftVec(m_rotation); }
    Vec3 upVector() const noexcept { return math::rotatedUpVec(m_rotation); }
    Vec3 downVector() const noexcept { return math::rotatedDownVec(m_rotation); }

    CMatrix worldMatrix() const noexcept
    {
      return createWorldMatrixTRS(m_location, m_rotation, m_scale);
    }

    CMatrix lookAtMatrix() const noexcept
    {
      return createLookAtMatrix(m_location, math::rotatedForwardVec(m_rotation), math::rotatedUpVec(m_rotation));
    }

    void reset() noexcept
    {
      m_location = Vec3{};
      m_scale    = Vec3::one();
      m_rotation = Quat{};
    }


    FString toString() const
    {
      return FString("Location: ") + m_location.toString() + FString{"\nRotation: "} + m_rotation.toString()
             + FString{"\nScale: "} + m_scale.toString();
    }
  };
}
module;
#include "Helper.h"
#include "Vector.h"
#include "Quat.h"
#include "Matrix.h"

export module Engine.Foundation.Math:Transform;
import Engine.Foundation.CoreTypes;
import :VectorUtils;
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
    CVector<float, 3> m_translation;
    CVector<float, 3> m_scale;
    CQuaternion<float> m_rotation;

  public:
    //================= CTORS =================
    CTransform() noexcept
      : m_translation{},
        m_scale{CVector<float, 3>::one()},
        m_rotation{}
    {
    }

    explicit CTransform(const CVector<float, 3>& location) noexcept
      : m_translation{location},
        m_scale{CVector<float, 3>::one()},
        m_rotation{}
    {
    }

    explicit CTransform(const CVector<float, 3>& location, const CQuaternion<float>& rotation) noexcept
      : m_translation{location},
        m_scale{CVector<float, 3>::one()},
        m_rotation{rotation}
    {
    }

    explicit CTransform(const CVector<float, 3>& location, const CQuaternion<float>& rotation, const CVector<float, 3>& scale) noexcept
      : m_translation{location},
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
      XMMatrixDecompose(&scale, &rotation, &translation, matrix.toSIMD());
      m_translation = CVector<float, 3>{XMVectorGetX(translation), XMVectorGetY(translation), XMVectorGetZ(translation)};
      m_rotation = CQuaternion<float>::fromSIMD(rotation);
      m_scale    = CVector<float, 3>{XMVectorGetX(scale), XMVectorGetY(scale), XMVectorGetZ(scale)};
    }

    // ================= STANDARD MEMBERS =================
    CTransform(const CTransform&) noexcept            = default;
    CTransform& operator=(const CTransform&) noexcept = default;
    CTransform(CTransform&&) noexcept                 = default;
    CTransform& operator=(CTransform&&) noexcept      = default;

    //================= COMPARE =================
    bool operator==(const CTransform& rhs) const noexcept
    {
      return std::tie(m_translation, m_scale, m_rotation) == std::tie(rhs.m_translation, rhs.m_scale, rhs.m_rotation);
    }

    bool operator!=(const CTransform& rhs) const noexcept { return !((*this) == rhs); }

    bool isNearEqual(const CTransform& rhs, float epsilon = 1e-4) const noexcept
    {
      return m_translation.isNearEqual(rhs.m_translation, epsilon) && m_scale.isNearEqual(rhs.m_scale, epsilon)
             && m_rotation.isNearEqual(rhs.m_rotation, epsilon);
    }

    // ================= Methods =================
    void setTranslation(const CVector<float, 3>& loc) noexcept { m_translation = loc; }
    const CVector<float, 3>& translation() const noexcept { return m_translation; }
    void setRotation(const CQuaternion<float>& rot) noexcept { m_rotation = rot; }
    const CQuaternion<float>& rotation() const noexcept { return m_rotation; }
    void setScale(const CVector<float, 3>& scale) noexcept { m_scale = scale; }
    const CVector<float, 3>& scale() const noexcept { return m_scale; }

    void addTranslation(const CVector<float, 3>& loc) noexcept { m_translation += loc; }
    void addRotation(const CQuaternion<float>& rot) noexcept { m_rotation *= rot; }
    void addScale(const CVector<float, 3>& scale) noexcept { m_scale += scale; }
    
    CVector<float, 3> forwardVector() const noexcept { return rotatedForwardVec(m_rotation); }
    CVector<float, 3> backwardVector() const noexcept { return rotatedBackwardVec(m_rotation); }
    CVector<float, 3> rightVector() const noexcept { return rotatedRightVec(m_rotation); }
    CVector<float, 3> leftVector() const noexcept { return rotatedLeftVec(m_rotation); }
    CVector<float, 3> upVector() const noexcept { return rotatedUpVec(m_rotation); }
    CVector<float, 3> downVector() const noexcept { return rotatedDownVec(m_rotation); }

    CMatrix worldMatrix() const noexcept
    {
      return createWorldMatrixTRS(m_translation, m_rotation, m_scale);
    }

    CMatrix lookAtMatrix() const noexcept
    {
      return createLookAtMatrix(m_translation, rotatedForwardVec(m_rotation), rotatedUpVec(m_rotation));
    }

    void reset() noexcept
    {
      m_translation = CVector<float, 3>{};
      m_scale    = CVector<float, 3>::one();
      m_rotation = CQuaternion<float>{};
    }

    void resetTranslation() noexcept { m_translation = CVector<float, 3>::zero(); }
    void resetRotation() noexcept { m_rotation = CQuaternion<float>{}; }
    void resetScale() noexcept { m_scale = CVector<float, 3>::one(); }

    // FString toString() const
    // {
    //   return FString("Translation: ") + m_translation.toString() + FString{"\nRotation: "} + m_rotation.toString()
    //          + FString{"\nScale: "} + m_scale.toString();
    // }
  };
}
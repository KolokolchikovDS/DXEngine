module;
#define XMGLOBALCONST inline constexpr
#include <DirectXMath.h>
export module Engine.Foundation.Math:Matrix;
import <optional>;

namespace math
{
  export class CMatrix
  {
  public:
    using value_type = DirectX::XMMATRIX;

    CMatrix() noexcept = default;

    constexpr explicit CMatrix(DirectX::FXMMATRIX m) noexcept
      : m_data(m)
    {
    }

    //================= STANDARD MEMBERS =================
    CMatrix(const CMatrix&) noexcept = default;
    CMatrix(CMatrix&&) noexcept      = default;

    CMatrix& operator=(const CMatrix&)     = default;
    CMatrix& operator=(CMatrix&&) noexcept = default;


    //================= OPERATORS =================
    [[nodiscard]] inline CMatrix operator*(const CMatrix& rhs) const noexcept { return CMatrix{m_data * rhs.m_data}; }

    inline CMatrix& operator*=(const CMatrix& rhs) noexcept
    {
      m_data *= rhs.m_data;
      return *this;
    }

    bool operator==(const CMatrix& rhs) const {return DirectX:}

    //================= ACCESS =================
    [[nodiscard]] DirectX::FXMMATRIX native() const noexcept { return m_data; }
    [[nodiscard]] DirectX::FXMVECTOR row0() const noexcept { return m_data.r[0]; }
    [[nodiscard]] DirectX::FXMVECTOR row1() const noexcept { return m_data.r[1]; }
    [[nodiscard]] DirectX::FXMVECTOR row2() const noexcept { return m_data.r[2]; }
    [[nodiscard]] DirectX::FXMVECTOR row3() const noexcept { return m_data.r[3]; }

    //================= METHODS =================

    [[nodiscard]] inline bool isNearEqual(const CMatrix& rhs, float epsilon = 1e-5f) const noexcept
    {
      using namespace DirectX;
      const XMMATRIX am = native();
      const XMMATRIX bm = rhs.native();
      const XMVECTOR e  = XMVectorReplicate(epsilon);
      return XMVector4NearEqual(am.r[0], bm.r[0], e)
             && XMVector4NearEqual(am.r[1], bm.r[1], e)
             && XMVector4NearEqual(am.r[2], bm.r[2], e)
             && XMVector4NearEqual(am.r[3], bm.r[3], e);
    }

    [[nodiscard]] inline CMatrix transpose() const noexcept { return CMatrix{DirectX::XMMatrixTranspose(m_data)}; }

    [[nodiscard]] CMatrix inverse() const noexcept
    {
      auto det = DirectX::XMVECTOR{};
      auto res = DirectX::XMMatrixInverse(&det, m_data);
      return (DirectX::XMVectorGetX(det) != 0.0f) ? CMatrix{res} : CMatrix{};
    }

    [[nodiscard]] CMatrix inverseUnsafe() const noexcept
    {
      return CMatrix{DirectX::XMMatrixInverse(nullptr, m_data)};
    }

    [[nodiscard]] float determinant() const noexcept
    {
      return DirectX::XMVectorGetX(DirectX::XMMatrixDeterminant(m_data));
    }

    [[nodiscard]] inline CMatrix multiplyTranspose(const CMatrix& rhs) const noexcept
    {
      return CMatrix{DirectX::XMMatrixMultiplyTranspose(m_data, rhs.m_data)};
    }

    [[nodiscard]] inline bool isIdentity() const noexcept { return DirectX::XMMatrixIsIdentity(m_data); }
    [[nodiscard]] inline bool isNaN() const noexcept { return DirectX::XMMatrixIsNaN(m_data); }
    inline void reset() noexcept { m_data = DirectX::XMMatrixIdentity(); }

  private:
    value_type m_data = DirectX::XMMatrixIdentity();
  };
}

export using Matrix = math::CMatrix;
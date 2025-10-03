module;
#include <DirectXMath.h>
export module Engine.Foundation.Math:Matrix;

namespace math
{
  export class CMatrix
  {
    DirectX::XMMATRIX m_data = DirectX::XMMatrixIdentity();

  public:
    constexpr CMatrix() noexcept = default;

    constexpr explicit CMatrix(const DirectX::XMMATRIX& m) noexcept
      : m_data(m)
    {
    }

    constexpr explicit CMatrix(DirectX::XMMATRIX&& m) noexcept
      : m_data(m)
    {
    }

    //================= STANDARD MEMBERS =================
    CMatrix(const CMatrix&) noexcept = default;
    CMatrix(CMatrix&&) noexcept      = default;

    CMatrix& operator=(const CMatrix&)     = default;
    CMatrix& operator=(CMatrix&&) noexcept = default;


    //================= OPERATORS =================
    inline CMatrix operator*(const CMatrix& rhs) const noexcept { return CMatrix{m_data * rhs.m_data}; }

    inline CMatrix& operator*=(const CMatrix& rhs) noexcept
    {
      m_data *= rhs.m_data;
      return *this;
    }

    //================= METHODS =================
    inline const DirectX::XMMATRIX& getNative() const noexcept { return m_data; }
    inline CMatrix getTranspose() const noexcept { return CMatrix{DirectX::XMMatrixTranspose(m_data)}; }

    inline CMatrix getInverse() const noexcept
    {
      auto det = DirectX::XMMatrixDeterminant(m_data);
      return CMatrix{DirectX::XMMatrixInverse(&det, m_data)};
    }

    inline CMatrix multiplyTranspose(const CMatrix& rhs) const noexcept
    {
      return CMatrix{DirectX::XMMatrixMultiplyTranspose(m_data, rhs.m_data)};
    }

    inline bool isIdentity() const noexcept { return DirectX::XMMatrixIsIdentity(m_data); }
    inline void reset() noexcept { m_data = DirectX::XMMatrixIdentity(); }
    

  };
}
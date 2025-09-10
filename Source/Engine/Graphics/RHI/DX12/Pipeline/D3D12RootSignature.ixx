module;
#include <d3d12.h>
#include <wrl.h>

export module Engine.Graphics.RHI.DX12.Pipeline.RootSignature;
import Engine.Foundation.CoreTypes;

namespace dx12
{
  export class CD3D12RootParameter
  {
  public:
    CD3D12RootParameter();
    ~CD3D12RootParameter();
    CD3D12RootParameter(const CD3D12RootParameter&)                = delete;
    CD3D12RootParameter& operator=(const CD3D12RootParameter&)     = delete;
    CD3D12RootParameter(const CD3D12RootParameter&&) noexcept      = default;
    CD3D12RootParameter& operator=(CD3D12RootParameter&&) noexcept = default;

    void clear() noexcept;
    void initAsConstants(uint32 register, uint32 numDwords, D3D12_SHADER_VISIBILITY visibility = D3D12_SHADER_VISIBILITY_ALL, uint32 Space = 0) noexcept;
    void initAsConstantBuffer(uint32 register, D3D12_SHADER_VISIBILITY visibility = D3D12_SHADER_VISIBILITY_ALL, uint32 space = 0) noexcept;
    void initAsBufferSrv(uint32 register, D3D12_SHADER_VISIBILITY visibility = D3D12_SHADER_VISIBILITY_ALL, uint32 space = 0) noexcept;
    void initAsBufferUav(uint32 register, D3D12_SHADER_VISIBILITY visibility = D3D12_SHADER_VISIBILITY_ALL, uint32 space = 0) noexcept;
    void initAsDescriptorRange(
        D3D12_DESCRIPTOR_RANGE_TYPE type,
        uint32 register,
        uint32 count,
        D3D12_SHADER_VISIBILITY visibility = D3D12_SHADER_VISIBILITY_ALL,
        uint32 space                       = 0) noexcept;
    [[nodiscard]] inline const D3D12_ROOT_PARAMETER& get() const noexcept
    {
      return m_rootParam;
    }

  private:
    void initAsDescriptorTable(uint32 rangeCount, D3D12_SHADER_VISIBILITY visibility = D3D12_SHADER_VISIBILITY_ALL);
    void setTableRange(uint32 rangeIndex, D3D12_DESCRIPTOR_RANGE_TYPE type, uint32 register, uint32 count, uint32 space = 0) const;

    D3D12_ROOT_PARAMETER m_rootParam;
  };


  export class CD3D12RootSignature
  {
  public:
    CD3D12RootSignature(const WString& name, uint32 size);
    ~CD3D12RootSignature() = default;

    CD3D12RootParameter* getParam(size_t entryIndex);
    const CD3D12RootParameter* getParam(size_t entryIndex) const;
    void finalize(D3D12_ROOT_SIGNATURE_FLAGS flags = D3D12_ROOT_SIGNATURE_FLAG_NONE);
    [[nodiscard]] inline ID3D12RootSignature* getSignature() const
    {
      return m_pRootSignature.Get();
    }
    [[nodiscard]] bool isIndexValid(size_t entryIndex) const noexcept;

  private:
    WString m_name{};
    Vector<CD3D12RootParameter> m_params;
    Microsoft::WRL::ComPtr<ID3D12RootSignature> m_pRootSignature;
    bool m_bIsFinalized = false;
  };
}
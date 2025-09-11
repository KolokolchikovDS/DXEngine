export module Engine.Graphics.RHI.DX12.Pipeline.RootSignatureManager;
import Engine.Graphics.RHI.DX12.Pipeline.RootSignature;
import Engine.Foundation.CoreTypes;
import <memory>;

namespace dx12
{
  export class CD3D12RootSignatureManager
  {
  public:
    CD3D12RootSignatureManager();
    ~CD3D12RootSignatureManager();

    CD3D12RootSignature* getRootSignature(const WString& name);
    const CD3D12RootSignature* getRootSignature(const WString& name) const;

  private:
    void buildBaseRootSignature();
    void buildPostProcessRootSignature();
    void buildBilateralBlurRootSignature();
    [[nodiscard]] bool checkContains(const WString& name) const;

    static constexpr size_t m_standardRootSigSize      = 5;
    static constexpr size_t m_postProcessRootSigSize   = 3;
    static constexpr size_t m_bilateralBlurRootSigSize = 3;
    HashMap<WString, std::unique_ptr<CD3D12RootSignature>> m_rootSignatures;
  };
}
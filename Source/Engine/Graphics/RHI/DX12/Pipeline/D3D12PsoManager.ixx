export module Engine.Graphics.RHI.DX12.Pipeline.PsoManager;
import Engine.Graphics.RHI.DX12.Pipeline.Pso;
import Engine.Graphics.RHI.DX12.Pipeline.InputLayoutManager;
import Engine.Graphics.RHI.DX12.Pipeline.RootSignatureManager;
import Engine.Graphics.RHI.DX12.Pipeline.ShaderManager;
import Engine.Foundation.CoreTypes;
import <memory>;
import <unordered_map>;

namespace dx12
{
  class CD3D12PsoManager
  {
    using GraphicPsoUnMap = std::unordered_map<WString, std::unique_ptr<CD3D12GraphicPso>>;
    using ComputePsoUnMap = std::unordered_map<WString, std::unique_ptr<CD3D12ComputePso>>;
  
  public:
    CD3D12PsoManager();
    ~CD3D12PsoManager();

    CD3D12GraphicPso* getGraphicPso(const WString& name);
    CD3D12ComputePso* getComputePso(const WString& name);
    const CD3D12GraphicPso* getGraphicPso(const WString& name) const;
    const CD3D12ComputePso* getComputePso(const WString& name) const;

  private:
    bool hasGraphicPso(const WString& name) const;
    bool hasComputePso(const WString& name) const;
    void buildGraphicPsos();
    void buildComputePsos();

    std::unique_ptr<CD3D12RootSignatureManager> m_rootSignatureManager = nullptr;
    std::unique_ptr<CD3D12ShaderManager> m_shaderManager = nullptr;
    std::unique_ptr<CD3D12InputLayoutManager> m_inputLayoutManager = nullptr;
    GraphicPsoUnMap m_graphicPsos{};
    ComputePsoUnMap m_computePsos{};
  };
}

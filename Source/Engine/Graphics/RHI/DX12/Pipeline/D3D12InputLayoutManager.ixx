export module Engine.Graphics.RHI.DX12.Pipeline.InputLayoutManager;
import Engine.Graphics.RHI.DX12.Pipeline.InputLayout;
import Engine.Foundation.CoreTypes;


namespace dx12
{
  class CD3D12InputLayoutManager
  {
  public:
    CD3D12InputLayoutManager();
    ~CD3D12InputLayoutManager();
    CD3D12InputLayoutManager(const CD3D12InputLayoutManager&)                      = delete;
    CD3D12InputLayoutManager& operator=(const CD3D12InputLayoutManager&)           = delete;
    CD3D12InputLayoutManager(const CD3D12InputLayoutManager&&) noexcept            = delete;
    CD3D12InputLayoutManager& operator=(const CD3D12InputLayoutManager&&) noexcept = delete;

    const CD3D12InputLayout& getInputLayout(const WString& name) const;

  private:
    void buildInputLayouts();
    void buildStandardInputLayout();
    void buildTreeSpriteInputLayout();

    HashMap<WString, CD3D12InputLayout> m_inputLayouts;
  };
}
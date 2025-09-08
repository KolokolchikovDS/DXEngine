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

    const CD3D12InputLayout& getStandardInputLayout(const WString& name) const;
    const CD3D12InputLayout& getTreeSpriteInputLayout(const WString& name) const;

  private:
    void buildInputLayouts();
    void buildStandardInputLayout();
    void buildTreeSpriteInputLayout();

    static constexpr size_t m_layoutSize = 3;
    CD3D12InputLayout m_standardLayout{m_layoutSize};
    CD3D12InputLayout m_treeSpriteLayout{m_layoutSize};
  };
}
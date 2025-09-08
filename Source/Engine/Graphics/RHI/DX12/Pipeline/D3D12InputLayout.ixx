module;
#include <d3d12.h>
export module Engine.Graphics.RHI.DX12.Pipeline.InputLayout;
import Engine.Foundation.CoreTypes;

namespace dx12
{
  export class CD3D12InputLayout
  {
  public:
    CD3D12InputLayout(size_t size);
    void addInputElementDesc(const D3D12_INPUT_ELEMENT_DESC& layout);
    void finalize();
    const D3D12_INPUT_LAYOUT_DESC& getInputLayoutDescriptor() const;

  private:
    Vector<D3D12_INPUT_ELEMENT_DESC> m_inputLayout{};
    D3D12_INPUT_LAYOUT_DESC m_inputLayoutDesc{};
  };
}


module Engine.Graphics.RHI.DX12.Pipeline.InputLayout;

dx12::CD3D12InputLayout::CD3D12InputLayout(size_t size)
{
  if (size > m_inputLayout.capacity())
    m_inputLayout.reserve(size);
}

void dx12::CD3D12InputLayout::addInputElementDesc(const D3D12_INPUT_ELEMENT_DESC& layout)
{
  m_inputLayout.push_back(layout);
}

void dx12::CD3D12InputLayout::finalize()
{
  m_inputLayoutDesc = D3D12_INPUT_LAYOUT_DESC{m_inputLayout.data(), static_cast<UINT>(m_inputLayout.size())};
}

const D3D12_INPUT_LAYOUT_DESC& dx12::CD3D12InputLayout::getInputLayoutDescriptor() const
{
  return m_inputLayoutDesc;
}
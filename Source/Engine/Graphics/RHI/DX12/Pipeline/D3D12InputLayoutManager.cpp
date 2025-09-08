module;
#include <d3d12.h>
module Engine.Graphics.RHI.DX12.Pipeline.InputLayoutManager;
import Engine.Graphics.RHI.DX12.Pipeline.InputLayout;
import Engine.Foundation.Logger;

dx12::CD3D12InputLayoutManager::CD3D12InputLayoutManager()
{
  buildInputLayouts();
}

dx12::CD3D12InputLayoutManager::~CD3D12InputLayoutManager() = default;

const dx12::CD3D12InputLayout& dx12::CD3D12InputLayoutManager::getInputLayout(const WString& name) const
{
  if (m_inputLayouts.contains(name))
    return m_inputLayouts.at(name);
  logError("Can't find input layout ", name);
}

void dx12::CD3D12InputLayoutManager::buildInputLayouts()
{
  buildStandardInputLayout();
  buildTreeSpriteInputLayout();
}

void dx12::CD3D12InputLayoutManager::buildStandardInputLayout()
{
  constexpr size_t layoutSize = 3;
  CD3D12InputLayout standardLayout{layoutSize};
  standardLayout.addInputElementDesc({"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0});
  standardLayout.addInputElementDesc({"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0});
  standardLayout.addInputElementDesc({"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0});
  standardLayout.finalize();
  m_inputLayouts[L"base"] = standardLayout;
}

void dx12::CD3D12InputLayoutManager::buildTreeSpriteInputLayout()
{
  constexpr size_t layoutSize = 3;
  CD3D12InputLayout treeSpriteLayout{layoutSize};
  treeSpriteLayout.addInputElementDesc({"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0});
  treeSpriteLayout.addInputElementDesc({"SIZE", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0});
  treeSpriteLayout.finalize();
  m_inputLayouts[L"treeSprite"] = treeSpriteLayout;
}
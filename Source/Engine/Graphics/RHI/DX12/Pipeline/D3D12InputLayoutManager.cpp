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

const dx12::CD3D12InputLayout& dx12::CD3D12InputLayoutManager::getStandardInputLayout(const WString& name) const
{
  return m_standardLayout;
}

const dx12::CD3D12InputLayout& dx12::CD3D12InputLayoutManager::getTreeSpriteInputLayout(const WString& name) const
{
  return m_treeSpriteLayout;
}

void dx12::CD3D12InputLayoutManager::buildInputLayouts()
{
  buildStandardInputLayout();
  buildTreeSpriteInputLayout();
}

void dx12::CD3D12InputLayoutManager::buildStandardInputLayout()
{
  constexpr size_t layoutSize = 3;
  m_standardLayout.addInputElementDesc({"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0});
  m_standardLayout.addInputElementDesc({"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0});
  m_standardLayout.addInputElementDesc({"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 24, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0});
  m_standardLayout.finalize();
}

void dx12::CD3D12InputLayoutManager::buildTreeSpriteInputLayout()
{
  m_treeSpriteLayout.addInputElementDesc({"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0});
  m_treeSpriteLayout.addInputElementDesc({"SIZE", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0});
  m_treeSpriteLayout.finalize();
}
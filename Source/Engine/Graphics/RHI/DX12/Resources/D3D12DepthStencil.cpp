module;
#include <d3d12.h>
module Engine.Graphics.RHI.DX12.Resources.CD3D12DepthStencil;
import Engine.Graphics.RHI.DX12.Device;
import Engine.Graphics.RHI.DX12.Memory.HeapManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import <cassert>;


dx12::CD3D12DepthStencil::CD3D12DepthStencil(const WString& name, uint32 width, uint32 height, DXGI_FORMAT format, D3D12_RESOURCE_STATES state)
{
  initialize(name, width, height, format, state);
}

dx12::CD3D12DepthStencil::~CD3D12DepthStencil()
{
  destroy();
}

void dx12::CD3D12DepthStencil::initialize(const WString& name, uint32 width, uint32 height, DXGI_FORMAT format, D3D12_RESOURCE_STATES state)
{
  if (IsInitialized())
    return;

  m_width  = width;
  m_height = height;
  m_format = format;
  buildResource(name, state);
  buildDescriptors();
}

void dx12::CD3D12DepthStencil::onResize(uint32 newWidth, uint32 newHeight)
{
  if (m_width == newWidth && m_height == newHeight)
    return;

  m_width  = newWidth;
  m_height = newHeight;
  destroy();
  buildResource(getName(), getCurrentState());
  buildDescriptors();
}

void dx12::CD3D12DepthStencil::buildResource(const WString& name, D3D12_RESOURCE_STATES state)
{
  D3D12_RESOURCE_DESC resourceDesc = {};
  resourceDesc.Dimension           = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
  resourceDesc.Alignment           = 0;
  resourceDesc.Width               = m_width;
  resourceDesc.Height              = m_height;
  resourceDesc.DepthOrArraySize    = 1;
  resourceDesc.MipLevels           = 1;
  resourceDesc.Format              = m_format;
  resourceDesc.SampleDesc.Count    = 1;
  resourceDesc.SampleDesc.Quality  = 0;
  resourceDesc.Layout              = D3D12_TEXTURE_LAYOUT_UNKNOWN;
  resourceDesc.Flags               = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

  D3D12_CLEAR_VALUE optClear{};
  optClear.Format                     = m_format;
  optClear.DepthStencil.Depth   = 1.0f;
  optClear.DepthStencil.Stencil = 0;

  D3D12_HEAP_PROPERTIES heapProps = {};
  heapProps.Type                  = D3D12_HEAP_TYPE_DEFAULT;

  createResource(name, &heapProps, D3D12_HEAP_FLAG_NONE, &resourceDesc, state, &optClear);
}

void dx12::CD3D12DepthStencil::buildDescriptors()
{
  m_dsvDescriptorHandle = CD3D12DescriptorHeapManager::allocateDsv();
  if (m_dsvDescriptorHandle.isNull())
  {
    logError("Failed to allocate DSV descriptor");
    assert(false);
    return;
  }
  CD3D12Device::getDevice()->CreateDepthStencilView(getResource(), nullptr, m_dsvDescriptorHandle.getCpuHandle());
}

void dx12::CD3D12DepthStencil::destroy()
{
  destroyResource();
  destroyDescriptorHandles();
}

void dx12::CD3D12DepthStencil::destroyDescriptorHandles() const
{
  CD3D12DescriptorHeapManager::deallocateDsv(m_dsvDescriptorHandle);
}
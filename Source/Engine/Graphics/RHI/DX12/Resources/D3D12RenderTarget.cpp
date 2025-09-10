module;
#include <d3d12.h>
#include <d3dx12.h>
module Engine.Graphics.RHI.DX12.Resources.RenderTarget;
import Engine.Graphics.RHI.DX12.Device;
import Engine.Graphics.RHI.DX12.Memory.HeapManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Logger;
import <cassert>;

dx12::CD3D12RenderTarget::CD3D12RenderTarget(
    const WString& name,
    UINT width,
    UINT height,
    DXGI_FORMAT format,
    D3D12_CLEAR_VALUE clearValue,
    D3D12_RESOURCE_DIMENSION resourceDimension,
    D3D12_RESOURCE_STATES state)
{
  initialize(name, width, height, format, clearValue, resourceDimension, state);
}

dx12::CD3D12RenderTarget::CD3D12RenderTarget(
    const WString& name,
    UINT width,
    UINT height,
    DXGI_FORMAT format,
    D3D12_RESOURCE_DIMENSION resourceDimension,
    ID3D12Resource* existingResource,
    D3D12_RESOURCE_STATES state)
{
  initializeAsBackBuffer(name, width, height, format, resourceDimension, existingResource, state);
}

void dx12::CD3D12RenderTarget::initialize(
    const WString& name,
    UINT width,
    UINT height,
    DXGI_FORMAT format,
    D3D12_CLEAR_VALUE clearValue,
    D3D12_RESOURCE_DIMENSION resourceDimension,
    D3D12_RESOURCE_STATES state)
{
  if (isInitialized())
    return;

  assert(m_width < 1000000 && m_height < 1000000);

  m_width             = width;
  m_height            = height;
  m_format            = format;
  m_clearValue        = clearValue;
  m_resourceDimension = resourceDimension;
  buildResource(name, state);
  buildDescriptors();
}

void dx12::CD3D12RenderTarget::initializeAsBackBuffer(
    const WString& name,
    UINT width,
    UINT height,
    DXGI_FORMAT format,
    D3D12_RESOURCE_DIMENSION resourceDimension,
    ID3D12Resource* existingResource,
    D3D12_RESOURCE_STATES state)
{
  if (isInitialized())
    return;

  assert(existingResource);
  assert(m_width < 1000000 && m_height < 1000000);

  if (!existingResource)
  {
    logError("Existing resource is null.");
    return;
  }

  setResource(name, existingResource, state);
  m_width  = width;
  m_height = height;
  m_format = format;
  buildDescriptors();
}

dx12::CD3D12RenderTarget::~CD3D12RenderTarget()
{
  destroy();
}

void dx12::CD3D12RenderTarget::onResize(UINT newWidth, UINT newHeight)
{
  if ((m_width != newWidth) || (m_height != newHeight))
  {
    m_width  = newWidth;
    m_height = newHeight;
    destroy();
    buildResource(getName(), getCurrentState());
    buildDescriptors();
  }
}

void dx12::CD3D12RenderTarget::buildResource(const WString& name, D3D12_RESOURCE_STATES state)
{
  CD3DX12_HEAP_PROPERTIES HeapProps(D3D12_HEAP_TYPE_DEFAULT);

  D3D12_RESOURCE_DESC resourceDesc;
  ZeroMemory(&resourceDesc, sizeof(D3D12_RESOURCE_DESC));
  resourceDesc.Dimension          = m_resourceDimension;
  resourceDesc.Alignment          = 0;
  resourceDesc.Width              = m_width;
  resourceDesc.Height             = m_height;
  resourceDesc.DepthOrArraySize   = 1;
  resourceDesc.MipLevels          = 1;
  resourceDesc.Format             = m_format;
  resourceDesc.SampleDesc.Count   = 1;
  resourceDesc.SampleDesc.Quality = 0;
  resourceDesc.Layout             = D3D12_TEXTURE_LAYOUT_UNKNOWN;
  resourceDesc.Flags              = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;

  createResource(name, &HeapProps, D3D12_HEAP_FLAG_NONE, &resourceDesc, state, &m_clearValue);
}

void dx12::CD3D12RenderTarget::buildDescriptors()
{
  m_srvDescriptorHandle = CD3D12DescriptorHeapManager::allocateCbvSrvUav();
  if (m_srvDescriptorHandle.isNull())
  {
    logError("Failed to allocate SRV descriptor.");
    return;
  }
  m_rtvDescriptorHandle = CD3D12DescriptorHeapManager::allocateRtv();
  if (m_rtvDescriptorHandle.isNull())
  {
    logError("Failed to allocate RTV descriptor.");
    return;
  }

  D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
  srvDesc.Shader4ComponentMapping         = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
  srvDesc.Format                          = m_format;
  srvDesc.ViewDimension                   = D3D12_SRV_DIMENSION_TEXTURE2D;
  srvDesc.Texture2D.MostDetailedMip       = 0;
  srvDesc.Texture2D.MipLevels             = 1;

  CD3D12Device::getDevice()->CreateShaderResourceView(getResource(), &srvDesc, m_srvDescriptorHandle.getCpuHandle());
  CD3D12Device::getDevice()->CreateRenderTargetView(getResource(), nullptr, m_rtvDescriptorHandle.getCpuHandle());
}

void dx12::CD3D12RenderTarget::destroy()
{
  destroyResource();
  destroyDescriptorHandles();
}

void dx12::CD3D12RenderTarget::destroyDescriptorHandles() const
{
  CD3D12DescriptorHeapManager::deallocateRtv(m_rtvDescriptorHandle);
  CD3D12DescriptorHeapManager::deallocateCbvSrvUav(m_srvDescriptorHandle);
}
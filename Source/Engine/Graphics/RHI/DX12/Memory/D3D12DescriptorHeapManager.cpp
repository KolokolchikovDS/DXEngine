module;
#include <d3d12.h>
module Engine.Graphics.RHI.DX12.Memory.HeapManager;
import Engine.Foundation.Logger;
import <cassert>;

dx12::CD3D12DescriptorHeapManager::CD3D12DescriptorHeapManager()
{
  m_rtvAllocator       = std::make_unique<CD3D12DescriptorAllocator<D3D12_DESCRIPTOR_HEAP_FLAG_NONE>>(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
  m_dsvAllocator       = std::make_unique<CD3D12DescriptorAllocator<D3D12_DESCRIPTOR_HEAP_FLAG_NONE>>(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
  m_cbvSrvUavAllocator = std::make_unique<CD3D12DescriptorAllocator<D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE>>(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
  assert(m_rtvAllocator);
  assert(m_dsvAllocator);
  assert(m_cbvSrvUavAllocator);
}

dx12::CD3D12DescriptorHandle dx12::CD3D12DescriptorHeapManager::allocateRtv(uint32 count)
{
  return m_rtvAllocator->allocate(count);
}

dx12::CD3D12DescriptorHandle dx12::CD3D12DescriptorHeapManager::allocateDsv(uint32 count)
{
  return m_dsvAllocator->allocate(count);
}

dx12::CD3D12DescriptorHandle dx12::CD3D12DescriptorHeapManager::allocateCbvSrvUav(uint32 count)
{
  return m_cbvSrvUavAllocator->allocate(count);
}

void dx12::CD3D12DescriptorHeapManager::deallocateRtv(const CD3D12DescriptorHandle& descriptorHandle)
{
  m_rtvAllocator->deallocate(descriptorHandle);
}

void dx12::CD3D12DescriptorHeapManager::deallocateDsv(const CD3D12DescriptorHandle& descriptorHandle)
{
  m_dsvAllocator->deallocate(descriptorHandle);
}

void dx12::CD3D12DescriptorHeapManager::deallocateCbvSrvUav(const CD3D12DescriptorHandle& descriptorHandle)
{
  m_cbvSrvUavAllocator->deallocate(descriptorHandle);
}
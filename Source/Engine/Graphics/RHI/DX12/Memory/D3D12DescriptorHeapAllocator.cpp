module;
#include <d3d12.h>
#include <wrl.h>
module Engine.Graphics.RHI.DX12.Memory.Allocator;
import Engine.Graphics.RHI.DX12.Device;
import Engine.Graphics.RHI.DX12.CheckError;
import Engine.Foundation.Logger;
import <cassert>;

template <D3D12_DESCRIPTOR_HEAP_FLAGS TheapFlag>
dx12::CD3D12DescriptorAllocator<TheapFlag>::CD3D12DescriptorAllocator(D3D12_DESCRIPTOR_HEAP_TYPE type)
  : m_type(type),
    m_heapFlag(TheapFlag)
{
  static_assert(
      TheapFlag == D3D12_DESCRIPTOR_HEAP_FLAG_NONE || TheapFlag == D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE,
      "Invalid heap flag for CD3D12DescriptorAllocator!");

  if (auto pDevice   = CD3D12Device::getDevice())
    m_descriptorSize = pDevice->GetDescriptorHandleIncrementSize(m_type);

  if (m_type == D3D12_DESCRIPTOR_HEAP_TYPE::D3D12_DESCRIPTOR_HEAP_TYPE_RTV)
    m_numDescriptorsPerHeap = 128;

  if (m_heapFlag == D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE)
  {
    m_bIsGpuVisible         = true;
    m_numDescriptorsPerHeap = 1024;
  }
  createNewHeapAndHandle();
}


template <D3D12_DESCRIPTOR_HEAP_FLAGS TheapFlag>
dx12::CD3D12DescriptorAllocator<TheapFlag>::CD3D12DescriptorAllocator(CD3D12DescriptorAllocator&& other) noexcept
  : m_descriptorHeapPool(std::move(other.m_descriptorHeapPool)),
    m_type(other.m_type),
    m_currentHeap(other.m_currentHeap),
    m_currentHandle(other.m_currentHandle),
    m_descriptorSize(other.m_descriptorSize),
    m_remainingFreeHandles(other.m_remainingFreeHandles)
{
  other.m_currentHeap          = nullptr;
  other.m_descriptorSize       = 0;
  other.m_remainingFreeHandles = 0;
}

template <D3D12_DESCRIPTOR_HEAP_FLAGS TheapFlag>
dx12::CD3D12DescriptorAllocator<TheapFlag>& dx12::CD3D12DescriptorAllocator<TheapFlag>::operator=(CD3D12DescriptorAllocator<TheapFlag>&& other) noexcept
{
  if (this != &other)
  {
    m_descriptorHeapPool         = std::move(other.m_descriptorHeapPool);
    m_type                       = other.m_type;
    m_heapFlag                   = other.m_heapFlag;
    m_currentHeap                = other.m_currentHeap;
    m_currentHandle              = other.m_currentHandle;
    m_descriptorSize             = other.m_descriptorSize;
    m_remainingFreeHandles       = other.m_remainingFreeHandles;
    other.m_currentHeap          = nullptr;
    other.m_descriptorSize       = 0;
    other.m_remainingFreeHandles = 0;
  }
  return *this;
}

template <D3D12_DESCRIPTOR_HEAP_FLAGS THeapFlag>
dx12::CD3D12DescriptorHandle dx12::CD3D12DescriptorAllocator<THeapFlag>::allocate(uint32 count)
{
  assert(count > 0 && count < m_numDescriptorsPerHeap);

  std::lock_guard<std::mutex> lockGuard(m_allocationMutex);

  if (!m_releasedDescriptorHandle.empty())
    if (m_releasedDescriptorHandle.contains(count))
      if (auto it = m_releasedDescriptorHandle.find(count); it != m_releasedDescriptorHandle.end())
      {
        CD3D12DescriptorHandle retH = it->second;
        m_releasedDescriptorHandle.erase(it);
        return retH;
      }

  if (m_currentHeap == nullptr || m_remainingFreeHandles < count)
    createNewHeapAndHandle();

  CD3D12DescriptorHandle ret = m_currentHandle;
  m_currentHandle += count;
  m_remainingFreeHandles -= count;
  return ret;
}


template <D3D12_DESCRIPTOR_HEAP_FLAGS TheapFlag>
void dx12::CD3D12DescriptorAllocator<TheapFlag>::deallocate(const dx12::CD3D12DescriptorHandle& handle)
{
  if (!handle.isNull())
    m_releasedDescriptorHandle.emplace(handle.getDescriptorSize(), handle);
}

template <D3D12_DESCRIPTOR_HEAP_FLAGS TheapFlag>
ID3D12DescriptorHeap* dx12::CD3D12DescriptorAllocator<TheapFlag>::requestNewHeap()
{
  D3D12_DESCRIPTOR_HEAP_DESC Desc{};
  Desc.Type           = m_type;
  Desc.NumDescriptors = m_numDescriptorsPerHeap;
  Desc.Flags          = m_heapFlag;
  Desc.NodeMask       = 1;

  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> pHeap;

  if (auto device = CD3D12Device::getDevice())
    device->CreateDescriptorHeap(&Desc, IID_PPV_ARGS(&pHeap)) >> Check;

  m_descriptorHeapPool.emplace_back(pHeap);
  logInfo("Create new descriptor heap");
  return pHeap.Get();
}

template <D3D12_DESCRIPTOR_HEAP_FLAGS TheapFlag>
void dx12::CD3D12DescriptorAllocator<TheapFlag>::createNewHandle()
{
  if (m_bIsGpuVisible)
    m_currentHandle = CD3D12DescriptorHandle{m_currentHeap->GetCPUDescriptorHandleForHeapStart(), m_currentHeap->GetGPUDescriptorHandleForHeapStart(),
                                             m_descriptorSize};
  else
    m_currentHandle = CD3D12DescriptorHandle{m_currentHeap->GetCPUDescriptorHandleForHeapStart(), m_descriptorSize};
}

template <D3D12_DESCRIPTOR_HEAP_FLAGS TheapFlag>
void dx12::CD3D12DescriptorAllocator<TheapFlag>::createNewHeapAndHandle()
{
  m_currentHeap = requestNewHeap();
  assert(m_currentHeap && "Failed to create a new descriptor heap!");
  createNewHandle();
  m_remainingFreeHandles = m_numDescriptorsPerHeap;
}
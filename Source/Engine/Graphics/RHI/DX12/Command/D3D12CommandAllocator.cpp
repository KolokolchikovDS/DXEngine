module;
#include <combaseapi.h>
#include <d3d12.h>
#include <wrl.h>

module Engine.Graphics.RHI.DX12.Command.Allocator;
import Engine.Graphics.RHI.DX12.CheckError;
import Engine.Graphics.RHI.DX12.Device;
import Engine.Foundation.Logger;
import <string>;
import <cassert>;


dx12::CD3D12CommandAllocator::CD3D12CommandAllocator(int32 id)
  : m_id{id}
{
  CD3D12Device::getDevice8()->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(m_pCommandAlloc.GetAddressOf())) >> Check;
  std::wstring name = L"Command List Allocator ID: " + std::to_wstring(m_id);
  m_pCommandAlloc->SetName(name.c_str()) >> Check;
  logInfo("Command List Allocator has been created");
}

ID3D12CommandAllocator* dx12::CD3D12CommandAllocator::getCommandListAllocator()
{
  if (!m_pCommandAlloc)
    return nullptr;
  return m_pCommandAlloc.Get();
}

const ID3D12CommandAllocator* dx12::CD3D12CommandAllocator::getCommandListAllocator() const
{
  if (!m_pCommandAlloc)
    return nullptr;
  return m_pCommandAlloc.Get();
}

bool dx12::CD3D12CommandAllocator::resetCommandAllocatorIfFenceComplited(uint64 fence) const
{
  if (m_fence > fence)
    return false;
  m_pCommandAlloc->Reset() >> Check;
  return true;
}
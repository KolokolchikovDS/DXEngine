module;
#include <combaseapi.h>

module Engine.Graphics.RHI.DX12.Command.Allocator;
import Engine.Graphics.RHI.DX12.CheckError;
import Engine.Foundation.Logger;
import <string>;
import <cassert>;


dx12::CD3D12CommandAllocator::CD3D12CommandAllocator(ID3D12Device* device, int32 id)
{
  assert(device);
  m_id = (id);
  if (device)
  {
    device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(m_pCommandAlloc.GetAddressOf())) >> Check;
    std::wstring name = L"Command List Allocator ID: " + std::to_wstring(m_id);
    m_pCommandAlloc->SetName(name.c_str());
  }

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

bool dx12::CD3D12CommandAllocator::resetCommandAllocatorIfFenceComplited(UINT64 fence)
{
  if (m_fence > fence)
  {
    logInfo("Current Fence value of this allocator is not fulfilled. It is necessary to wait for execution.");
    return false;
  }
  m_pCommandAlloc->Reset();
  return true;
}
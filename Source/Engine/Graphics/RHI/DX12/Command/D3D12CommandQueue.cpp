module;
#include <d3d12.h>
#include <wrl.h>

module Engine.Graphics.RHI.DX12.Command.Queue;
import Engine.Graphics.RHI.DX12.Device;
import Engine.Graphics.RHI.DX12.CheckError;
import Engine.Foundation.Logger;
import <cassert>;
import <cmath>;

dx12::CD3D12CommandQueue::CD3D12CommandQueue(CD3D12Device& device, D3D12_COMMAND_LIST_TYPE type)
  : m_type(type)
{
  m_eventHandle = CreateEventEx(nullptr, nullptr, false, EVENT_ALL_ACCESS);
  assert(m_eventHandle);

  device.getDevice8()->CreateFence(m_currentFenceValue, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_fence)) >> Check;
  assert(m_fence);

  D3D12_COMMAND_QUEUE_DESC queueDesc = {};
  queueDesc.Type                     = m_type;
  queueDesc.Flags                    = D3D12_COMMAND_QUEUE_FLAG_NONE;
  queueDesc.Priority                 = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
  queueDesc.NodeMask                 = 0;

  device.getDevice8()->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_commandQueue)) >> Check;
  assert(m_commandQueue);
  m_commandQueue->SetName(L"Command Queue") >> Check;
}

dx12::CD3D12CommandQueue::~CD3D12CommandQueue()
{
  closeEvent();
}

dx12::CD3D12CommandQueue::CD3D12CommandQueue(CD3D12CommandQueue&& other) noexcept
  : m_currentFenceValue(other.m_currentFenceValue),
    m_lastCompletedFenceValue(other.m_lastCompletedFenceValue),
    m_fence(std::move(other.m_fence)),
    m_commandQueue(std::move(other.m_commandQueue)),
    m_eventHandle(other.m_eventHandle),
    m_type(other.m_type)
{
}

dx12::CD3D12CommandQueue& dx12::CD3D12CommandQueue::operator=(CD3D12CommandQueue&& other) noexcept
{
  if (this == &other)
    return *this;
  
  closeEvent();
  m_currentFenceValue       = other.m_currentFenceValue;
  m_lastCompletedFenceValue = other.m_lastCompletedFenceValue;
  m_fence                   = std::move(other.m_fence);
  m_commandQueue            = std::move(other.m_commandQueue);
  m_eventHandle             = other.m_eventHandle;
  m_type                    = other.m_type;
  return *this;
}

UINT64 dx12::CD3D12CommandQueue::executeCommandList(CD3D12CommandList& list)
{
  if (!list.close())
    logInfo("Command list allready is closed");

  std::lock_guard<std::mutex> LockGuard(m_fenceMutex);
  ID3D12CommandList* pCmdLists[] = {list.getCommandList()};
  m_commandQueue->ExecuteCommandLists(_countof(pCmdLists), pCmdLists);
  m_commandQueue->Signal(m_fence.Get(), ++m_currentFenceValue);
  list.setFenceValue(m_currentFenceValue);
  return m_currentFenceValue;
}

bool dx12::CD3D12CommandQueue::waitForFence(UINT64 fenceValue)
{
  if (isFenceComplete(fenceValue))
    return true;
  else
  {
    std::lock_guard<std::mutex> LockGuard(m_eventMutex);
    m_fence->SetEventOnCompletion(fenceValue, m_eventHandle);
    WaitForSingleObject(m_eventHandle, INFINITE);
    m_lastCompletedFenceValue = fenceValue;
    return true;
  }
}

bool dx12::CD3D12CommandQueue::flushCommandQueue()
{
  std::lock_guard<std::mutex> LockGuard(m_eventMutex);
  m_commandQueue->Signal(m_fence.Get(), ++m_currentFenceValue) >> Check;
  if (m_fence->GetCompletedValue() < m_currentFenceValue)
  {
    m_fence->SetEventOnCompletion(m_currentFenceValue, m_eventHandle);
    WaitForSingleObject(m_eventHandle, INFINITE);
  }
  logInfo("Command queue has been flushed.");
  m_lastCompletedFenceValue = m_currentFenceValue;
  return true;
}

bool dx12::CD3D12CommandQueue::isFenceComplete(UINT64 FenceValue)
{
  if (FenceValue > m_lastCompletedFenceValue)
    m_lastCompletedFenceValue = std::max(m_lastCompletedFenceValue, m_fence->GetCompletedValue());
  return FenceValue <= m_lastCompletedFenceValue;
}

void dx12::CD3D12CommandQueue::closeEvent()
{
  if (!m_eventHandle)
    return;
  CloseHandle(m_eventHandle);
  m_eventHandle = nullptr;
}
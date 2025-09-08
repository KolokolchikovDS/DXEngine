module;
#include <d3d12.h>
module Engine.Graphics.RHI.DX12.Command.Manager;
import Engine.Graphics.RHI.DX12.Device;
import Engine.Foundation.Logger;
import <cassert>;

dx12::CD3D12CommandManager::CD3D12CommandManager()
{
  m_pCommandQueue = std::make_unique<CD3D12CommandQueue>(D3D12_COMMAND_LIST_TYPE_DIRECT);
  assert(m_pCommandQueue);

  m_commandListStorage.reserve(m_baseNumCommandLists);
  for (size_t i = 0; i < m_baseNumCommandLists; ++i)
  {
    m_commandListStorage.push_back(std::make_unique<CD3D12CommandList>(static_cast<int32>(i)));
    m_freeCommandListsPool.push(m_commandListStorage[i].get());
  }
}

dx12::CD3D12CommandManager::~CD3D12CommandManager() = default;

dx12::CD3D12CommandList* dx12::CD3D12CommandManager::getFreeCommandListAndResetIt(CD3D12Pso& pso)
{
  std::lock_guard<std::mutex> lockGuard(m_commandListMutex);

  if (!m_freeCommandListsPool.empty())
  {
    auto cmdListPtr = m_freeCommandListsPool.top();
    if (m_pCommandQueue->getLastCompletedFenceValue() < cmdListPtr->getFenceValue())
      m_pCommandQueue->waitForFence(cmdListPtr->getFenceValue());

    if (!cmdListPtr->resetAllocatorAndCommandList(pso, m_pCommandQueue->getLastCompletedFenceValue()))
    {
      logError("Error ResetAllocatorAndCommandList");
      return nullptr;
    }
    m_freeCommandListsPool.pop();
    return cmdListPtr;
  }
  else
  {
    m_commandListStorage.push_back(std::make_unique<CD3D12CommandList>(static_cast<int32>(m_commandListStorage.size())));
    return m_commandListStorage.back().get();
  }
}

UINT64 dx12::CD3D12CommandManager::returnAndExecuteCommandList(CD3D12CommandList& commandList)
{
  std::lock_guard<std::mutex> lockGuard(m_commandListMutex);
  UINT64 fenceValue = m_pCommandQueue->executeCommandList(commandList);
  m_freeCommandListsPool.push(&commandList);
  return fenceValue;
}

bool dx12::CD3D12CommandManager::flushCommandQueue() const
{
  if (!m_pCommandQueue)
    return false;
  return m_pCommandQueue->flushCommandQueue();
}

void dx12::CD3D12CommandManager::waitForFence(UINT64 fenceValue) const
{
  return m_pCommandQueue->waitForFence(fenceValue);
}


ID3D12CommandQueue* dx12::CD3D12CommandManager::getCommandQueue()
{
  assert(m_pCommandQueue);
  if (!m_pCommandQueue)
    return nullptr;

  return m_pCommandQueue->getCommandQueue();
}
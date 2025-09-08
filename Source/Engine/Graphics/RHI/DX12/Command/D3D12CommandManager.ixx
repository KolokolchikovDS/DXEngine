module;
#include <d3d12.h>
export module Engine.Graphics.RHI.DX12.Command.Manager;
import Engine.Graphics.RHI.DX12.Command.List;
import Engine.Graphics.RHI.DX12.Command.Queue;
import Engine.Graphics.RHI.DX12.Pipeline.Pso;
import Engine.Foundation.CoreTypes;
import <mutex>;
import <memory>;


namespace dx12
{
  auto CommandListComparator = [](CD3D12CommandList* l1, CD3D12CommandList* l2) { return l1->getFenceValue() < l2->getFenceValue(); };

  class CD3D12CommandManager
  {
  public:
    CD3D12CommandManager();
    ~CD3D12CommandManager();
    CD3D12CommandManager(const CD3D12CommandManager&)                = delete;
    CD3D12CommandManager& operator=(const CD3D12CommandManager&)     = delete;
    CD3D12CommandManager(CD3D12CommandManager&&) noexcept            = delete;
    CD3D12CommandManager& operator=(CD3D12CommandManager&&) noexcept = delete;

    CD3D12CommandList* getFreeCommandListAndResetIt(CD3D12Pso& pso);
    [[nodiscard]] uint64 returnAndExecuteCommandList(CD3D12CommandList& commandList);
    bool flushCommandQueue() const;
    void waitForFence(uint64 fenceValue) const;
    ID3D12CommandQueue* getCommandQueue();

  private:
    std::unique_ptr<CD3D12CommandQueue> m_pCommandQueue;
    Vector<std::unique_ptr<CD3D12CommandList>> m_commandListStorage;
    PriorityQueue<CD3D12CommandList*, Vector<CD3D12CommandList*>, decltype(CommandListComparator)> m_freeCommandListsPool;
    std::mutex m_commandListMutex;
    static constexpr int16 m_baseNumCommandLists = 8;
  };
}
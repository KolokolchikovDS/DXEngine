export module Engine.Graphics.RHI.DX12.Command.Manager;
import Engine.Graphics.RHI.DX12.Command.List;
import Engine.Graphics.RHI.DX12.Command.Queue;
import Engine.Graphics.RHI.DX12.Device;
import Engine.Foundation.CoreTypes;
import <mutex>;


namespace dx12
{
  class CD3D12CommandQueue;
  class CD3D12CommandList;
  
  // Comparator for priority queue of CommandLists. Compares FenceValues.
  auto CommandListComparator = [](CD3D12CommandList* l1, CD3D12CommandList* l2) { return l1->getFenceValue() < l2->getFenceValue(); };

  /// \brief Manages a pool of CommandLists and provides an interface to retrieve, reset, and execute them.
  ///
  /// This class is responsible for maintaining a pool of reusable CommandLists. It ensures efficient resource usage by recycling CommandLists after they have been executed. The
  /// class also provides thread-safe access to the pool through a mutex.
  ///
  /// Key responsibilities:
  /// - Maintaining ownership of all CommandLists (`mCommandListStorage`).
  /// - Providing free CommandLists via `GetFreeCommandListAndResetIt`.
  /// - Returning executed CommandLists to the pool via `ReturnAndExecuteCommandList`.
  /// - Managing the CommandQueue (`mCommandQueueDirect`) for executing commands.
  class CD3D12CommandManager
  {
  public:
    CD3D12CommandManager(CD3D12Device& device);
    ~CD3D12CommandManager();
    CD3D12CommandManager(const CD3D12CommandManager&)                = delete;
    CD3D12CommandManager& operator=(const CD3D12CommandManager&)     = delete;
    CD3D12CommandManager(CD3D12CommandManager&&) noexcept            = delete;
    CD3D12CommandManager& operator=(CD3D12CommandManager&&) noexcept = delete;

    /// \brief Retrieves a free CommandList from the pool, resets it, and prepares it for reuse.
    /// \param pso Pointer to the Pipeline State Object (PSO) used to reset the CommandList.
    /// \return A pointer to the ready-to-use CommandList, or nullptr if no free CommandList is available.
    CD3D12CommandList* getFreeCommandListAndResetIt(Pso* pso);

    /// \brief Executes the given CommandList and returns it to the pool of free CommandLists.
    /// \param commandList Pointer to the CommandList to execute and return to the pool.
    /// \return The fence value associated with the executed CommandList.
    [[nodiscard]] uint64 returnAndExecuteCommandList(CD3D12CommandList* commandList);

    /// \brief Flushes the command queue to ensure all pending commands are executed.
    /// This function checks if the CommandQueue is valid and then calls its FlushCommandQueue method.
    /// Flushing the queue ensures that all previously submitted commands are completed before proceeding.
    bool flushCommandQueue();

    /// \brief Waits for a specific fence value to be signaled by the GPU.
    /// \param fenceValue The fence value to wait for.
    /// \return True if the fence value is successfully waited for, false otherwise.
    bool waitForFence(uint64 fenceValue);
    
    CD3D12CommandQueue& GetCommandQueue();
    
  private:
    CD3D12CommandQueue m_commandQueue;
    Vector<CD3D12CommandList> m_commandListStorage;
    PriorityQueue<CD3D12CommandList*, Vector<CD3D12CommandList*>, decltype(CommandListComparator)> m_freeCommandListsPool;
    std::mutex m_commandListMutex;
  };
}
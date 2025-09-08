module;
#include <d3d12.h>
#include <wrl.h>

export module Engine.Graphics.RHI.DX12.Command.Queue;
import Engine.Graphics.RHI.DX12.Command.List;
import Engine.Foundation.CoreTypes;
import <mutex>;


namespace dx12
{
  export class CD3D12CommandQueue
  {
  public:
    CD3D12CommandQueue(D3D12_COMMAND_LIST_TYPE type);
    ~CD3D12CommandQueue();
    CD3D12CommandQueue(const CD3D12CommandQueue&)            = delete;
    CD3D12CommandQueue& operator=(const CD3D12CommandQueue&) = delete;
    CD3D12CommandQueue(CD3D12CommandQueue&& other) noexcept;
    CD3D12CommandQueue& operator=(CD3D12CommandQueue&& other) noexcept;
    
    [[nodiscard]] uint64 executeCommandList(CD3D12CommandList& list);
    void waitForFence(uint64 fenceValue);
    [[nodiscard]] bool flushCommandQueue();
    [[nodiscard]] bool isFenceComplete(uint64 FenceValue);
    [[nodiscard]] inline D3D12_COMMAND_LIST_TYPE getType() const noexcept { return m_type; }
    [[nodiscard]] inline uint64 getCurrentFenceValue() const noexcept { return m_currentFenceValue; }
    [[nodiscard]] inline uint64 getLastCompletedFenceValue() const noexcept { return m_lastCompletedFenceValue; }
    [[nodiscard]] inline ID3D12CommandQueue* getCommandQueue() const { return m_commandQueue.Get(); }

  private:
    void closeEvent();

    uint64 m_currentFenceValue                                = 1;
    uint64 m_lastCompletedFenceValue                          = 0;
    Microsoft::WRL::ComPtr<ID3D12Fence1> m_fence              = nullptr;
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> m_commandQueue = nullptr;
    HANDLE m_eventHandle                                      = nullptr;
    D3D12_COMMAND_LIST_TYPE m_type;
    std::mutex m_fenceMutex;
    std::mutex m_eventMutex;
  };
}
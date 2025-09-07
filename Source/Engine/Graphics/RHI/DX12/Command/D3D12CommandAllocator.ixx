module;
#include <d3d12.h>
#include <wrl.h>

export module Engine.Graphics.RHI.DX12.Command.Allocator;
import Engine.Foundation.CoreTypes;
import Engine.Graphics.RHI.DX12.Device;

namespace dx12
{
  export class CD3D12CommandAllocator
  {
  public:
    CD3D12CommandAllocator(CD3D12Device& device, int32 id);
    CD3D12CommandAllocator(const CD3D12CommandAllocator&)                      = delete;
    CD3D12CommandAllocator& operator=(const CD3D12CommandAllocator&)           = delete;
    CD3D12CommandAllocator(CD3D12CommandAllocator&& other) noexcept            = default;
    CD3D12CommandAllocator& operator=(CD3D12CommandAllocator&& other) noexcept = default;

    inline uint64 getFenceValue() const noexcept { return m_fence; }
    inline void setFenceValue(uint64 value) noexcept { m_fence = value; }
    ID3D12CommandAllocator* getCommandListAllocator();
    const ID3D12CommandAllocator* getCommandListAllocator() const;

    bool resetCommandAllocatorIfFenceComplited(uint64 fence) const;

  private:
    uint64 m_fence                                                 = 0;
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> m_pCommandAlloc = nullptr;
    int32 m_id                                                     = -1;
  };
}
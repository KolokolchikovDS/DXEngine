module;
#include <d3d12.h>
#include <wrl.h>
export module Engine.Graphics.RHI.DX12.Memory.Allocator;
import Engine.Foundation.CoreTypes;
import Engine.Graphics.RHI.DX12.Memory.Handle;
import <mutex>;
import <cassert>;


namespace dx12
{
  export template <D3D12_DESCRIPTOR_HEAP_FLAGS THeapFlag>
  class CD3D12DescriptorAllocator
  {
  public:
    CD3D12DescriptorAllocator(D3D12_DESCRIPTOR_HEAP_TYPE type);
    ~CD3D12DescriptorAllocator()                                           = default;
    CD3D12DescriptorAllocator(const CD3D12DescriptorAllocator&)            = delete;
    CD3D12DescriptorAllocator& operator=(const CD3D12DescriptorAllocator&) = delete;
    CD3D12DescriptorAllocator(CD3D12DescriptorAllocator&& other) noexcept;
    CD3D12DescriptorAllocator& operator=(CD3D12DescriptorAllocator&& other) noexcept;

    [[nodiscard]] CD3D12DescriptorHandle allocate(uint32 count = 1);
    void deallocate(const CD3D12DescriptorHandle& handle);

  private:
    ID3D12DescriptorHeap* requestNewHeap();
    void createNewHandle();
    void createNewHeapAndHandle();

    UINT16 m_numDescriptorsPerHeap = 32;
    std::mutex m_allocationMutex{};
    Vector<Microsoft::WRL::ComPtr<ID3D12DescriptorHeap>> m_descriptorHeapPool{};
    MultiHashMap<uint32, CD3D12DescriptorHandle> m_releasedDescriptorHandle{};
    D3D12_DESCRIPTOR_HEAP_TYPE m_type{};
    D3D12_DESCRIPTOR_HEAP_FLAGS m_heapFlag = THeapFlag;
    ID3D12DescriptorHeap* m_currentHeap    = nullptr;
    CD3D12DescriptorHandle m_currentHandle{};
    uint32 m_descriptorSize       = 0;
    uint32 m_remainingFreeHandles = 0;
    bool m_bIsGpuVisible          = false;
  };
}
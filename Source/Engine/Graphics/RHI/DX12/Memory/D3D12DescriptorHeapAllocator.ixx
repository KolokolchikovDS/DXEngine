module;
#include <d3d12.h>
#include <wrl.h>
export module Engine.Graphics.RHI.DX12.Memory.Allocator;
import Engine.Foundation.CoreTypes;
import <mutex>;
import <cassert>;


namespace dx12
{
  constexpr auto g_gpuVirtualAddressNull    = (D3D12_GPU_VIRTUAL_ADDRESS)0;
  constexpr auto g_gpuVirtualAddressUnknown = (D3D12_GPU_VIRTUAL_ADDRESS)-1;

  export class CD3D12DescriptorHandle
  {
  public:
    CD3D12DescriptorHandle()
    {
      m_cpuHandle.ptr = g_gpuVirtualAddressUnknown;
      m_gpuHandle.ptr = g_gpuVirtualAddressUnknown;
    }

    CD3D12DescriptorHandle(D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle, uint32 descriptorSize)
      : m_cpuHandle(cpuHandle),
        m_gpuHandle(g_gpuVirtualAddressUnknown),
        m_descriptorSize(descriptorSize)
    {
      assert(m_descriptorSize > 0);
    }

    CD3D12DescriptorHandle(D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle, uint32 descriptorSize)
      : m_cpuHandle(cpuHandle),
        m_gpuHandle(gpuHandle),
        m_descriptorSize(descriptorSize)
    {
      assert(m_descriptorSize > 0);
    }

    void operator+=(int32 countDescriptors)
    {
      if (m_cpuHandle.ptr != g_gpuVirtualAddressUnknown)
        m_cpuHandle.ptr += countDescriptors * m_descriptorSize;
      if (m_gpuHandle.ptr != g_gpuVirtualAddressUnknown)
        m_gpuHandle.ptr += countDescriptors * m_descriptorSize;
    }

    bool operator==(const CD3D12DescriptorHandle& other) const { return m_cpuHandle.ptr == other.m_cpuHandle.ptr && m_gpuHandle.ptr == other.m_gpuHandle.ptr; }

    bool operator!=(const CD3D12DescriptorHandle& other) const { return !(*this == other); }

    inline D3D12_CPU_DESCRIPTOR_HANDLE getCpuHandle() const noexcept { return m_cpuHandle; }
    inline D3D12_GPU_DESCRIPTOR_HANDLE getGpuHandle() const noexcept { return m_gpuHandle; }
    inline size_t getCpuPtr() const noexcept { return m_cpuHandle.ptr; }
    inline uint64_t getGpuPtr() const noexcept { return m_gpuHandle.ptr; }
    inline bool isNull() const noexcept { return m_cpuHandle.ptr == g_gpuVirtualAddressUnknown; }
    inline bool isShaderVisible() const noexcept { return m_gpuHandle.ptr != g_gpuVirtualAddressUnknown; }
    inline uint32 getDescriptorSize() const noexcept { return m_descriptorSize; }

    inline void reset() noexcept
    {
      m_cpuHandle.ptr  = g_gpuVirtualAddressUnknown;
      m_gpuHandle.ptr  = g_gpuVirtualAddressUnknown;
      m_descriptorSize = 0;
    }

  private:
    D3D12_CPU_DESCRIPTOR_HANDLE m_cpuHandle;
    D3D12_GPU_DESCRIPTOR_HANDLE m_gpuHandle;
    uint32 m_descriptorSize = 0;
  };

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
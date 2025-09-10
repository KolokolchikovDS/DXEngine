module;
#include <d3d12.h>
export module Engine.Graphics.RHI.DX12.Memory.HeapManager;
import Engine.Graphics.RHI.DX12.Memory.Allocator;
import Engine.Graphics.RHI.DX12.Memory.Handle;
import Engine.Foundation.CoreTypes;
import <memory>;

namespace dx12
{
  export class CD3D12DescriptorHeapManager
  {
  public:
    CD3D12DescriptorHeapManager();
    ~CD3D12DescriptorHeapManager()                                                 = default;
    CD3D12DescriptorHeapManager(const CD3D12DescriptorHeapManager&)                = delete;
    CD3D12DescriptorHeapManager& operator=(const CD3D12DescriptorHeapManager&)     = delete;
    CD3D12DescriptorHeapManager(CD3D12DescriptorHeapManager&&) noexcept            = delete;
    CD3D12DescriptorHeapManager& operator=(CD3D12DescriptorHeapManager&&) noexcept = delete;

    [[nodiscard]] static CD3D12DescriptorHandle allocateRtv(uint32 count = 1);
    [[nodiscard]] static CD3D12DescriptorHandle allocateDsv(uint32 count = 1);
    [[nodiscard]] static CD3D12DescriptorHandle allocateCbvSrvUav(uint32 count = 1);

    static void deallocateRtv(const CD3D12DescriptorHandle& descriptorHandle);
    static void deallocateDsv(const CD3D12DescriptorHandle& descriptorHandle);
    static void deallocateCbvSrvUav(const CD3D12DescriptorHandle& descriptorHandle);

  private:
    static std::unique_ptr<CD3D12DescriptorAllocator<D3D12_DESCRIPTOR_HEAP_FLAG_NONE>> m_rtvAllocator;
    static std::unique_ptr<CD3D12DescriptorAllocator<D3D12_DESCRIPTOR_HEAP_FLAG_NONE>> m_dsvAllocator;
    static std::unique_ptr<CD3D12DescriptorAllocator<D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE>> m_cbvSrvUavAllocator;
  };
}
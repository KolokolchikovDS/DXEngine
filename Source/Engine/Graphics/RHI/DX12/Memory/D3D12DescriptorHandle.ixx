module;
#include <d3d12.h>
export module Engine.Graphics.RHI.DX12.Memory.Handle;
import Engine.Foundation.CoreTypes;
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
    inline uint64 getGpuPtr() const noexcept { return m_gpuHandle.ptr; }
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
}
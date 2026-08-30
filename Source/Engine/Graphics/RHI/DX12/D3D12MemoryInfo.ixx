module;
#include <d3d12.h>
#include <dxgi1_6.h>
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RHI.DX12.MemoryInfo;

import Engine.Foundation.CoreTypes;


namespace dx12
{
  export struct GpuMemoryInfo
  {
    uint64 localUsageBytes     = 0;
    uint64 localBudgetBytes    = 0;
    uint64 nonLocalUsageBytes  = 0;
    uint64 nonLocalBudgetBytes = 0;
  };

  export GpuMemoryInfo queryGpuMemoryInfo(ID3D12Device* device)
  {
    GpuMemoryInfo res;
    if (!device)
      return res;

    static nvrhi::RefCountPtr<IDXGIFactory4> s_factory = []()
    {
      nvrhi::RefCountPtr<IDXGIFactory4> factory;
      if (FAILED(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory))))
        return nvrhi::RefCountPtr<IDXGIFactory4>{};
      return factory;
    }();
    if (!s_factory)
      return res;

    nvrhi::RefCountPtr<IDXGIAdapter> adapter;
    const auto luid = device->GetAdapterLuid();
    if (FAILED(s_factory->EnumAdapterByLuid(luid, IID_PPV_ARGS(&adapter))))
      return res;

    nvrhi::RefCountPtr<IDXGIAdapter3> adapter3;
    if (FAILED(adapter->QueryInterface(IID_PPV_ARGS(&adapter3))))
      return res;

    DXGI_QUERY_VIDEO_MEMORY_INFO local{};
    DXGI_QUERY_VIDEO_MEMORY_INFO nonLocal{};

    if (SUCCEEDED(adapter3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &local)))
    {
      res.localUsageBytes  = local.CurrentUsage;
      res.localBudgetBytes = local.Budget;
    }

    if (SUCCEEDED(adapter3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL, &nonLocal)))
    {
      res.nonLocalUsageBytes  = nonLocal.CurrentUsage;
      res.nonLocalBudgetBytes = nonLocal.Budget;
    }

    return res;
  }

  export GpuMemoryInfo queryGpuMemoryInfo(nvrhi::IDevice* device)
  {
    if (!device)
      return {};

    auto* nativeDevice = static_cast<ID3D12Device*>(device->getNativeObject(nvrhi::ObjectTypes::D3D12_Device));
    return queryGpuMemoryInfo(nativeDevice);
  }
}
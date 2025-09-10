module;
#include <d3d12.h>
#include <wrl.h>
export module Engine.Graphics.RHI.DX12.Resources.GpuResource;
import Engine.Foundation.CoreTypes;
import Engine.Graphics.RHI.DX12.Command.List;

namespace dx12
{
#define D3D12_GPU_VIRTUAL_ADDRESS_NULL ((D3D12_GPU_VIRTUAL_ADDRESS)0)
#define D3D12_GPU_VIRTUAL_ADDRESS_UNKNOWN ((D3D12_GPU_VIRTUAL_ADDRESS) - 1)

  export class CD3D12GpuResource
  {
  public:
    CD3D12GpuResource()          = default;
    virtual ~CD3D12GpuResource() = default;
    CD3D12GpuResource(ID3D12Resource* pResource, D3D12_RESOURCE_STATES currentState);
    CD3D12GpuResource(const CD3D12GpuResource& rhs);
    CD3D12GpuResource& operator=(const CD3D12GpuResource& rhs);
    CD3D12GpuResource(const CD3D12GpuResource&& rhs) noexcept;
    CD3D12GpuResource& operator=(const CD3D12GpuResource&& rhs) noexcept;

    inline ID3D12Resource* getResource() { return m_resource.Get(); }
    inline const ID3D12Resource* getResource() const { return m_resource.Get(); }
    inline ID3D12Resource** getAddressOf() { return m_resource.GetAddressOf(); }
    inline D3D12_GPU_VIRTUAL_ADDRESS getGpuVirtualAddress() const noexcept { return m_gpuVirtualAddress; }
    inline uint32 getVersionID() const noexcept { return m_versionId; }
    inline bool resourceIsInitialized() const noexcept { return m_resource; }
    inline void incrementVersion() { ++m_versionId; }

    void changeState(CD3D12CommandList* cmdList, D3D12_RESOURCE_STATES newState);
    inline D3D12_RESOURCE_STATES getCurrentState() const noexcept { return m_currentState; }
    Microsoft::WRL::ComPtr<ID3D12Resource>& getComPtr() { return m_resource; }
    inline WString getName() { return m_name; }
    
    void createResource(
        const WString& name,
        const D3D12_HEAP_PROPERTIES* pHeapProperties,
        D3D12_HEAP_FLAGS heapFlags,
        const D3D12_RESOURCE_DESC* pDesc,
        D3D12_RESOURCE_STATES initialResourceState,
        const D3D12_CLEAR_VALUE* pOptimizedClearValue);

    void createResource(
        const WString& name,
        const D3D12_HEAP_PROPERTIES* pHeapProperties,
        D3D12_HEAP_FLAGS heapFlags,
        const D3D12_RESOURCE_DESC* pDesc,
        D3D12_RESOURCE_STATES initialResourceState);

    void setResource(const WString& name, ID3D12Resource* resource, D3D12_RESOURCE_STATES state);

    void destroyResource();

  private:
    void setName(const WString& name);

    Microsoft::WRL::ComPtr<ID3D12Resource> m_resource = nullptr;
    D3D12_RESOURCE_STATES m_currentState              = D3D12_RESOURCE_STATE_COMMON;
    D3D12_GPU_VIRTUAL_ADDRESS m_gpuVirtualAddress     = D3D12_GPU_VIRTUAL_ADDRESS_NULL;
    uint32 m_versionId                               = 0;
    WString m_name{};
  };
}
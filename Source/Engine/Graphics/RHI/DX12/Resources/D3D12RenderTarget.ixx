module;
#include <d3d12.h>
export module Engine.Graphics.RHI.DX12.Resources.RenderTarget;
import Engine.Graphics.RHI.DX12.Resources.GpuResource;
import Engine.Graphics.RHI.DX12.Memory.Handle;
import Engine.Foundation.CoreTypes;

namespace dx12
{
  class CD3D12RenderTarget : public CD3D12GpuResource
  {
  public:
    CD3D12RenderTarget(
        const WString& name,
        uint32 width,
        uint32 height,
        DXGI_FORMAT format,
        D3D12_CLEAR_VALUE clearValue,
        D3D12_RESOURCE_DIMENSION resourceDimension,
        D3D12_RESOURCE_STATES state);
    CD3D12RenderTarget(
        const WString& name,
        uint32 width,
        uint32 height,
        DXGI_FORMAT format,
        D3D12_RESOURCE_DIMENSION resourceDimension,
        ID3D12Resource* existingResource,
        D3D12_RESOURCE_STATES state);

    CD3D12RenderTarget(const CD3D12RenderTarget& rhs)                      = delete;
    CD3D12RenderTarget& operator=(const CD3D12RenderTarget& rhs)           = delete;
    CD3D12RenderTarget(const CD3D12RenderTarget&& rhs) noexcept            = delete;
    CD3D12RenderTarget& operator=(const CD3D12RenderTarget&& rhs) noexcept = delete;
    ~CD3D12RenderTarget() override;

    [[nodiscard]] inline CD3D12DescriptorHandle& getSrvDescriptorHandle() noexcept { return m_srvDescriptorHandle; }
    [[nodiscard]] inline CD3D12DescriptorHandle& getRtvDescriptorHandle() noexcept { return m_rtvDescriptorHandle; }
    [[nodiscard]] bool isInitialized() const noexcept { return resourceIsInitialized() && !m_srvDescriptorHandle.isNull() && !m_rtvDescriptorHandle.isNull(); }
    void onResize(uint32 newWidth, uint32 newHeight);

  private:
    void buildResource(const WString& name, D3D12_RESOURCE_STATES state);
    void buildDescriptors();

    void destroy();
    void destroyDescriptorHandles() const;

    void initialize(
        const WString& name,
        uint32 width,
        uint32 height,
        DXGI_FORMAT format,
        D3D12_CLEAR_VALUE clearValue,
        D3D12_RESOURCE_DIMENSION resourceDimension,
        D3D12_RESOURCE_STATES state);
    void initializeAsBackBuffer(
        const WString& name,
        uint32 width,
        uint32 height,
        DXGI_FORMAT format,
        D3D12_RESOURCE_DIMENSION resourceDimension,
        ID3D12Resource* existingResource,
        D3D12_RESOURCE_STATES state);


    uint32 m_width       = 0;
    uint32 m_height      = 0;
    DXGI_FORMAT m_format = DXGI_FORMAT_R8G8B8A8_UNORM;
    D3D12_CLEAR_VALUE m_clearValue{};
    D3D12_RESOURCE_DIMENSION m_resourceDimension{};
    CD3D12DescriptorHandle m_srvDescriptorHandle{};
    CD3D12DescriptorHandle m_rtvDescriptorHandle{};
  };
}
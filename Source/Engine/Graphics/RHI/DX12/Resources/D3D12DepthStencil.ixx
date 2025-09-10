module;
#include <d3d12.h>
export module Engine.Graphics.RHI.DX12.Resources.CD3D12DepthStencil;
import Engine.Graphics.RHI.DX12.Resources.GpuResource;
import Engine.Graphics.RHI.DX12.Memory.Handle;
import Engine.Foundation.CoreTypes;


namespace dx12
{
  class CD3D12DepthStencil : public CD3D12GpuResource
  {

  public:
    CD3D12DepthStencil(const WString& name, uint32 width, uint32 height, DXGI_FORMAT format, D3D12_RESOURCE_STATES state);
    CD3D12DepthStencil(const CD3D12DepthStencil& rhs)                      = delete;
    CD3D12DepthStencil& operator=(const CD3D12DepthStencil& rhs)           = delete;
    CD3D12DepthStencil(const CD3D12DepthStencil&& rhs) noexcept            = delete;
    CD3D12DepthStencil& operator=(const CD3D12DepthStencil&& rhs) noexcept = delete;
    ~CD3D12DepthStencil() override;

    [[nodiscard]] inline CD3D12DescriptorHandle& getDsvDescriptorHandle() noexcept { return m_dsvDescriptorHandle; }
    [[nodiscard]] bool IsInitialized() const noexcept { return resourceIsInitialized() && !m_dsvDescriptorHandle.isNull(); }
    void onResize(uint32 newWidth, uint32 newHeight);

  private:
    void initialize(const WString& name, uint32 width, uint32 height, DXGI_FORMAT format, D3D12_RESOURCE_STATES state);
    void buildResource(const WString& name, D3D12_RESOURCE_STATES state);
    void buildDescriptors();
    void destroy();
    void destroyDescriptorHandles() const;

    uint32 m_width         = 0;
    uint32 m_height        = 0;
    DXGI_FORMAT m_format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    CD3D12DescriptorHandle m_dsvDescriptorHandle{};
  };
}
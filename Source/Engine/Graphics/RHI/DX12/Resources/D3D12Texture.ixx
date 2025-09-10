module;
#include <d3d12.h>
#include <wrl.h>
export module Engine.Graphics.RHI.DX12.Resources.CD3D12Texture;
import Engine.Graphics.RHI.DX12.Resources.GpuResource;
import Engine.Graphics.RHI.DX12.Memory.Handle;
import Engine.Graphics.RHI.DX12.Command.List;
import Engine.Foundation.CoreTypes;

namespace dx12
{
  class CD3D12Texture : public CD3D12GpuResource
  {
  public:
    CD3D12Texture( const WString& name, const WString& fileName, CD3D12CommandList* cmdList);
    ~CD3D12Texture() override;
    CD3D12Texture(const CD3D12Texture& rhs) = delete;
    CD3D12Texture& operator=(const CD3D12Texture& rhs) = delete;
    CD3D12Texture(const CD3D12Texture&& rhs) noexcept = delete;
    CD3D12Texture& operator=(const CD3D12Texture&& rhs) noexcept = delete;
    
    [[nodiscard]] inline CD3D12DescriptorHandle& getSrvDescriptorHandle() noexcept { return m_srvDescriptorHandle; }
    [[nodiscard]] bool isInitialized() const noexcept { return resourceIsInitialized() && !m_srvDescriptorHandle.isNull(); }

  private:
    void loadFromFile(const WString& name, CD3D12CommandList* cmdList);
    void buildDescriptors();

    WString m_filename;
    uint32 m_width = 0;
    uint32 m_height = 0;
    DXGI_FORMAT m_format = DXGI_FORMAT_R8G8B8A8_UNORM;
    Microsoft::WRL::ComPtr<ID3D12Resource> m_uploadHeap = nullptr;
    CD3D12DescriptorHandle m_srvDescriptorHandle{};
  };
}


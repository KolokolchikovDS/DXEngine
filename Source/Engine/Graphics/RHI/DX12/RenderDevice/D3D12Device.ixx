module;
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>

export module Engine.Graphics.RHI.DX12.Device;

namespace dx12
{
  export class CD3D12Device
  {
  public:
    CD3D12Device();
    ~CD3D12Device()                                   = default;
    CD3D12Device(const CD3D12Device&)                 = delete;
    CD3D12Device& operator=(const CD3D12Device&)      = delete;
    CD3D12Device(const CD3D12Device&& rhs)            = delete;
    CD3D12Device& operator=(const CD3D12Device&& rhs) = delete;

    static ID3D12Device* getDevice()
    {
      return m_pDevice.Get();
    }
    static IDXGIFactory* getFactory()
    {
      return m_pFactory.Get();
    }
    static ID3D12Device8* getDevice8()
    {
      return m_pDevice.Get();
    }
    static IDXGIFactory7* getFactory7()
    {
      return m_pFactory.Get();
    }

  private:
    void initialize();

    static inline Microsoft::WRL::ComPtr<IDXGIFactory7> m_pFactory = nullptr;
    static inline Microsoft::WRL::ComPtr<ID3D12Device8> m_pDevice  = nullptr;
  };
}

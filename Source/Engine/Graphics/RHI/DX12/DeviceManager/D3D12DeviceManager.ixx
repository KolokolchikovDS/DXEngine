module;
#include <nvrhi/d3d12.h>
#include <dxgi1_6.h>
export module Engine.Graphics.RHI.DX12.DeviceManager;
import :MessageCallback;


namespace dx12
{
  export class CD3D12DeviceManager
  {
  public:
    CD3D12DeviceManager();

  private:
    void createNativeDevice();
    void createNativeCommandQueue();
    
    nvrhi::RefCountPtr<ID3D12Device4> m_pDevice;
    nvrhi::RefCountPtr<IDXGIFactory4> m_pFactory;
    nvrhi::DeviceHandle m_rhiDevice;

    nvrhi::RefCountPtr<ID3D12CommandQueue> m_pGraphicsQueue;
    nvrhi::RefCountPtr<ID3D12CommandQueue> m_pComputeQueue;
    nvrhi::RefCountPtr<ID3D12CommandQueue> m_pCopyQueue;

    CD3D12MessageCallBack m_messageCallback{};
  };
}
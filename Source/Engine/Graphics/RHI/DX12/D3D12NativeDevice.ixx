module;
#include <d3d12.h>
#include <dxgi1_6.h>
#include <nvrhi/d3d12.h>
#include <string>
export module Engine.Graphics.RHI.DX12.NativeDevice;
import Engine.Foundation.Logger;
import Engine.Graphics.RHI.DX12.CheckError;


namespace dx12
{
  export class CD3D12NativeDevice
  {
  public:
    CD3D12NativeDevice(IDXGIFactory4* pFactory);

    ID3D12Device4* get() { return m_pDevice.Get(); }
    const ID3D12Device4* get() const { return m_pDevice.Get(); }

  private:
    nvrhi::RefCountPtr<ID3D12Device4> m_pDevice;
  };

  
  CD3D12NativeDevice::CD3D12NativeDevice(IDXGIFactory4* pFactory)
  {
    HRESULT hr;

    // Create DEVICE
    D3D_FEATURE_LEVEL featureLevels[] = {D3D_FEATURE_LEVEL_12_1, D3D_FEATURE_LEVEL_12_0, D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};

    // try to create hardware device
    hr = D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_12_2, IID_PPV_ARGS(&m_pDevice));
    if (SUCCEEDED(hr))
      logInfo("Device was created with D3D_FEATURE_LEVEL_12_2");
    else
    {
      for (const auto& fLevel : featureLevels)
      {
        hr = D3D12CreateDevice(nullptr, fLevel, IID_PPV_ARGS(&m_pDevice));
        if (SUCCEEDED(hr))
        {
          logInfo("Device was created with D3D_FEATURE_LEVEL_12_1 or above");
          break;
        }
      }
      // if create hardware device is failed, try to create WARP device
      if (FAILED(hr))
      {
        nvrhi::RefCountPtr<IDXGIAdapter> pWarpAdapter;
        if (pFactory)
        {
          pFactory->EnumWarpAdapter(IID_PPV_ARGS(&pWarpAdapter)) >> Check;
          hr = D3D12CreateDevice(pWarpAdapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&m_pDevice));

          if (SUCCEEDED(hr))
            logInfo("Device was created as WARP");
          else
            logInfo("Device has not been created");
        }
      }
    }

    m_pDevice->SetName(L"Device");

    D3D12_FEATURE_DATA_D3D12_OPTIONS9 featureData = {};
    m_pDevice->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS9, &featureData, sizeof(featureData));
    if (!featureData.MeshShaderPipelineStatsSupported)
      logError("MeshShaderPipelineStats is not supported");

#if defined(_DEBUG)
    nvrhi::RefCountPtr<ID3D12InfoQueue> pInfoQueue = nullptr;
    if (m_pDevice)
    {
      m_pDevice->QueryInterface(IID_PPV_ARGS(&pInfoQueue));
      if (pInfoQueue)
      {
        pInfoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, true) >> Check;
        //pInfoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, true) >> Check;
        //pInfoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, true) >> Check;
      }
    }
#endif

    logInfo("Create Native Device");
  }
}
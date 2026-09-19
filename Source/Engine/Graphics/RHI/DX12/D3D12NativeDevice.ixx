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

    D3D12_RAYTRACING_TIER raytracingTier() const { return m_raytracingTier; }

    // Inline ray tracing (RayQuery in compute shaders, DXR 1.1) is what the ray traced lighting
    // path traces its rays with: it needs no ray tracing pipeline state objects or shader tables.
    bool inlineRaytracingSupported() const { return m_raytracingTier >= D3D12_RAYTRACING_TIER_1_1; }

  private:
    nvrhi::RefCountPtr<ID3D12Device4> m_pDevice;
    D3D12_RAYTRACING_TIER m_raytracingTier = D3D12_RAYTRACING_TIER_NOT_SUPPORTED;
  };

  namespace
  {
    const char* raytracingTierName(D3D12_RAYTRACING_TIER tier)
    {
      switch (tier)
      {
        case D3D12_RAYTRACING_TIER_NOT_SUPPORTED: return "not supported";
        case D3D12_RAYTRACING_TIER_1_0: return "1.0";
        case D3D12_RAYTRACING_TIER_1_1: return "1.1";
        case D3D12_RAYTRACING_TIER_1_2: return "1.2";
        default: return "unknown";
      }
    }
  }


  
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

    D3D12_FEATURE_DATA_D3D12_OPTIONS5 options5 = {};
    m_pDevice->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5, &options5, sizeof(options5));
    m_raytracingTier = options5.RaytracingTier;
    logInfo("Ray tracing tier: ", raytracingTierName(m_raytracingTier));
    if (!inlineRaytracingSupported())
      logWarning("Inline ray tracing (DXR 1.1) is not available on this device: the ray traced lighting path stays off.");

#if defined(_DEBUG)
    nvrhi::RefCountPtr<ID3D12InfoQueue> pInfoQueue = nullptr;
    if (m_pDevice)
    {
      m_pDevice->QueryInterface(IID_PPV_ARGS(&pInfoQueue));
      if (pInfoQueue)
      {
        pInfoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, true) >> Check;
      }
    }
#endif

    logInfo("Create Native Device");
  }
}
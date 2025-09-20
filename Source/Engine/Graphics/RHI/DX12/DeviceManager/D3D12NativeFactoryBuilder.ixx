module;
#include <d3d12.h>
#include <dxgi1_6.h>
#include <nvrhi/d3d12.h>
export module Engine.Graphics.RHI.DX12.DeviceManager:NativeFactoryBuilder;
import Engine.Foundation.Logger;
import :CheckError;
import <string>;


namespace dx12
{
  export IDXGIFactory4* createNativeFactory()
  {
    HRESULT hr;
    IDXGIFactory4* pFactoryOut;

    // enable debug layer
#if defined(_DEBUG)
    nvrhi::RefCountPtr<ID3D12Debug> debugInterface;
    hr = D3D12GetDebugInterface(IID_PPV_ARGS(&debugInterface));
    if (SUCCEEDED(hr))
    {
      debugInterface->EnableDebugLayer();
      logInfo("Enable Debug Layer");
    }
    else
      logError("failure when creating a debug interface");


    nvrhi::RefCountPtr<ID3D12Debug3> debugInterface3;
    hr = D3D12GetDebugInterface(IID_PPV_ARGS(&debugInterface3));
    if (SUCCEEDED(hr))
    {
      debugInterface3->SetEnableGPUBasedValidation(true);
      debugInterface3->SetEnableSynchronizedCommandQueueValidation(true);
      logInfo("Enable GPUBasedValidation and SynchronizedCommandQueueValidation");
    }

    nvrhi::RefCountPtr<ID3D12Debug5> debugInterface5;
    hr = D3D12GetDebugInterface(IID_PPV_ARGS(&debugInterface5));
    if (SUCCEEDED(hr))
    {
      debugInterface5->SetEnableAutoName(true);
      logInfo("Enable Auto Name D3D Objects on debug");
    }
#endif

    // create FACTORY
    UINT CreateFactoryFlags = 0;
#if defined(_DEBUG)
    CreateFactoryFlags = DXGI_CREATE_FACTORY_DEBUG;
#endif
    CreateDXGIFactory2(CreateFactoryFlags, IID_PPV_ARGS(&pFactoryOut)) >> Check;

    return pFactoryOut;
  }
}
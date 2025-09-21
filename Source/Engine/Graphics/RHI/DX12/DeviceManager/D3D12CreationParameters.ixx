module;
#include <dxgi1_6.h>
#include <nvrhi/d3d12.h>
export module Engine.Graphics.RHI.DX12.DeviceManager:CreationParameters;
import Engine.Foundation.CoreTypes;

namespace dx12
{
  export struct SDeviceCreationParams
  {
    HWND windowHandle;
    
    int32 backBufferWidth          = 1280;
    int32 backBufferHeight         = 780;
    
    uint32 refreshRate             = 0;
    uint32 swapChainBufferCount    = 3;
    uint32 swapChainSampleCount    = 1;
    uint32 swapChainSampleQuality  = 0;
    uint32 maxFramesInFlight       = 2;
    DXGI_USAGE swapChainUsage      = DXGI_USAGE_SHADER_INPUT | DXGI_USAGE_RENDER_TARGET_OUTPUT;
    D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_11_1;
    nvrhi::Format swapChainFormat  = nvrhi::Format::SRGBA8_UNORM;
    
    bool enableDebugRuntime        = false;
    bool enableWarningsAsErrors    = false;
    bool enableGPUValidation       = false;
    bool enableHeapDirectlyIndexed = false;
    bool allowModeSwitch           = false;
    bool vsyncEnabled              = false;
    bool startFullscreen           = false;
  };


  export struct SBackBufferParams
  {
    HWND windowHandle;
    int32 backBufferWidth  = 1280;
    int32 backBufferHeight = 780;

    uint32 refreshRate            = 0;
    uint32 swapChainBufferCount   = 3;
    
    uint32 maximumFrameLatency = 2;

    DXGI_USAGE swapChainUsage     = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    nvrhi::Format swapChainFormat = nvrhi::Format::SRGBA8_UNORM;

    bool allowModeSwitch = false;
    bool vsyncEnabled    = false;
    bool startFullscreen = false;
  };


  
}
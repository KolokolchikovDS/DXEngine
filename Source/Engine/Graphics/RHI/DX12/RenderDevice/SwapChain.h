#pragma once
#include "GraphicCommonHeaders.h"
#include <array>
#include <RenderTarget.h>

class CD3D12CommandList;
class DepthStencil;

class SwapChain
{
    static constexpr UINT mSwapChainBufferCount = 2;
    Microsoft::WRL::ComPtr<IDXGISwapChain4> mSwapChain;
    std::array<std::unique_ptr<RenderTarget>, mSwapChainBufferCount> mSwapChainBuffer;
    UINT mCurrBackBufferIndex = 0;
    RenderTarget* mCurrBackBuffer;
    DXGI_FORMAT mBackBufferFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
    UINT mWidth = 1600;
    UINT mHeight = 800;


    

public:
    SwapChain(HWND windowHandle);
    ~SwapChain();

    void PreperingToStartDrawingFrame(CD3D12CommandList* cmdList);
    void PreperingToEndFrame(CD3D12CommandList* cmdList);
    void Present();

    void CycleToNextBackBuffer();

private:
    void Initialize(HWND windowHandle);
    D3D12_CPU_DESCRIPTOR_HANDLE GetCurrentBackBufferView();

}; 
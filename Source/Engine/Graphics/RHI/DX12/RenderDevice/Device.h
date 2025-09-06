#pragma once
#include "GraphicCommonHeaders.h"

class CD3D12Device
{
    static inline Microsoft::WRL::ComPtr<IDXGIFactory7> mFactory = nullptr;
    static inline Microsoft::WRL::ComPtr<ID3D12Device8> mDevice = nullptr;

public:
    CD3D12Device();
    ~CD3D12Device() = default;
    CD3D12Device(const CD3D12Device&) = delete;
    CD3D12Device& operator=(const CD3D12Device&) = delete;
    CD3D12Device(const CD3D12Device&& rhs) = delete;
    CD3D12Device& operator=(const CD3D12Device&& rhs) = delete;

    [[nodiscard]] static inline ID3D12Device* GetDevice() { return mDevice.Get(); }
    [[nodiscard]] static inline IDXGIFactory* GetFactory() { return mFactory.Get(); }
    [[nodiscard]] static inline ID3D12Device8* GetDevice8()  { return mDevice.Get(); }
    [[nodiscard]] static inline IDXGIFactory7* GetFactory7()  { return mFactory.Get(); }

private:
    void Initialize();
};
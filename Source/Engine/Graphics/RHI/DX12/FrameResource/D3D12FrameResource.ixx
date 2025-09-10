#pragma once
#include "D3D12Utils.h"
#include "GraphicCommonStructs.h"

template <typename T>
class CD3D12UploadBuffer;

// Stores the resources needed for the CPU to build the command lists
// for a frame.
class FrameResource
{
private:
    std::unique_ptr<CD3D12UploadBuffer<PassConstants>> PassCB = nullptr;
    std::unique_ptr<CD3D12UploadBuffer<MaterialConstants>> MaterialCB = nullptr;
    std::unique_ptr<CD3D12UploadBuffer<ObjectConstants>> ObjectCB = nullptr;

public:
    FrameResource(ID3D12Device* device, UINT passCount, UINT objectCount, UINT materialCount);
    FrameResource(const FrameResource& rhs) = delete;
    FrameResource& operator=(const FrameResource& rhs) = delete;
    FrameResource(const FrameResource&& rhs) = delete;
    FrameResource& operator=(const FrameResource&& rhs) = delete;
    ~FrameResource();

    [[nodiscard]] inline CD3D12UploadBuffer<PassConstants>* GetPassConstants() noexcept { return PassCB.get(); }
    [[nodiscard]] inline CD3D12UploadBuffer<MaterialConstants>* GetMaterialConstants() noexcept { return MaterialCB.get(); }
    [[nodiscard]] inline CD3D12UploadBuffer<ObjectConstants>* GetObjectConstants() noexcept { return ObjectCB.get(); }

private:
    void Initialize(ID3D12Device* device, UINT passCount, UINT objectCount, UINT materialCount);
};
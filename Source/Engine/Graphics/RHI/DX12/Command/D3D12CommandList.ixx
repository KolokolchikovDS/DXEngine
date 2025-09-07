#pragma once
#include "GraphicCommonHeaders.h"

class Pso;
class CD3D12CommandAllocator;
class CommandManager;
class ResourceManager;
class CommandQueue;


class CommandList
{
    friend CommandQueue;
    friend CommandManager;
    friend ResourceManager;

    std::unique_ptr<CD3D12CommandAllocator> mCommandAllocator;
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> mCommandList;
    bool bIsClosed = false;

    int mID = -1;

public:
    CommandList(ID3D12Device* device, UINT id);
    ~CommandList();
    CommandList(const CommandList&) = delete;
    CommandList& operator=(const CommandList&) = delete;

    CommandList(CommandList&& other) noexcept;
    CommandList& operator=(CommandList&& other) noexcept;

    [[nodiscard]] inline bool IsClosed() const noexcept { return bIsClosed; }
    [[nodiscard]] inline bool IsInitialized() const noexcept { return mCommandAllocator && mCommandList; }
    UINT64 GetFenceValue() const noexcept;

    void ResourceBarrier(UINT numBarriers, const D3D12_RESOURCE_BARRIER* barriers);
    void ClearRenderTargetView(D3D12_CPU_DESCRIPTOR_HANDLE renderTargetView, const FLOAT colorRGBA[4], UINT numRects, const D3D12_RECT* rects);
    void DrawInstanced(UINT vertexCountPerInstance, UINT instanceCount, UINT startVertexLocation, UINT startInstanceLocation);
    void SetPipelineState(ID3D12PipelineState* pipelineState);
    void SetGraphicsRootSignature(ID3D12RootSignature* rootSignature);
    void SetPrimitiveTopology(D3D12_PRIMITIVE_TOPOLOGY primitiveTopology);
    void SetVertexBuffers(UINT startSlot, UINT numViews, const D3D12_VERTEX_BUFFER_VIEW* views);
    void SetRenderTargets(UINT numRenderTargetDescriptors, const D3D12_CPU_DESCRIPTOR_HANDLE* renderTargetDescriptors, BOOL singleDescriptorHandle,
        const D3D12_CPU_DESCRIPTOR_HANDLE* depthStencilDescriptor);
    void ClearDepthStencilView(D3D12_CPU_DESCRIPTOR_HANDLE depthStencilView, D3D12_CLEAR_FLAGS clearFlags, FLOAT depth, UINT8 stencil, UINT numRects, const D3D12_RECT* pRects);
    void SetViewports(UINT NumViewports, const D3D12_VIEWPORT* pViewports);
    void SetScissorRects(UINT NumRects, const D3D12_RECT* pRects);

    [[nodiscard]] inline ID3D12GraphicsCommandList* GetCommandList() const noexcept { return mCommandList.Get(); }

private:
    void Initialize(ID3D12Device* device, UINT id);
  
    [[nodiscard]] bool IsValidState();
  
    [[nodiscard]] bool IsValidStateForReset();

    [[nodiscard]] bool ResetCommandList(ID3D12CommandAllocator* allocator, ID3D12PipelineState* pipelineState);

    [[nodiscard]] bool ResetAllocatorAndCommandList(Pso* pso, UINT64 queueLastCompletedFenceValue);

    [[nodiscard]] bool Close();

    void SetFenceValue(UINT64 value) noexcept;
};

module;
#include <d3d12.h>
#include <wrl.h>

export module Engine.Graphics.RHI.DX12.Command.List;
import Engine.Graphics.RHI.DX12.Command.Allocator;
import Engine.Graphics.RHI.DX12.Pipeline.Pso;
import Engine.Foundation.CoreTypes;

namespace dx12
{
  export class CD3D12CommandList
  {
  public:
    CD3D12CommandList(int32 id);
    ~CD3D12CommandList()                                    = default;
    CD3D12CommandList(const CD3D12CommandList&)             = delete;
    CD3D12CommandList& operator=(const CD3D12CommandList&)  = delete;
    CD3D12CommandList(CD3D12CommandList&& other) noexcept   = default;
    CD3D12CommandList& operator=(CD3D12CommandList&& other) = default;

    inline bool isClosed() const noexcept
    {
      return m_bIsClosed;
    }
    UINT64 getFenceValue() const noexcept;

    void resourceBarrier(uint32 numBarriers, const D3D12_RESOURCE_BARRIER* barriers) const;
    void clearRenderTargetView(D3D12_CPU_DESCRIPTOR_HANDLE renderTargetView, const float colorRGBA[4], uint32 numRects, const D3D12_RECT* rects) const;
    void drawInstanced(uint32 vertexCountPerInstance, uint32 instanceCount, uint32 startVertexLocation, uint32 startInstanceLocation) const;
    void setPipelineState(ID3D12PipelineState* pipelineState) const;
    void setGraphicsRootSignature(ID3D12RootSignature* rootSignature) const;
    void setPrimitiveTopology(D3D12_PRIMITIVE_TOPOLOGY primitiveTopology) const;
    void setVertexBuffers(uint32 startSlot, uint32 numViews, const D3D12_VERTEX_BUFFER_VIEW* views) const;
    void setRenderTargets(
        uint32 numRtDescriptors,
        const D3D12_CPU_DESCRIPTOR_HANDLE* rtDescriptor,
        BOOL singleDescriptorHandle,
        const D3D12_CPU_DESCRIPTOR_HANDLE* depthStencilDescriptor) const;
    void clearDepthStencilView(
        D3D12_CPU_DESCRIPTOR_HANDLE dsv,
        D3D12_CLEAR_FLAGS clearFlags,
        FLOAT depth,
        UINT8 stencil,
        uint32 numRects,
        const D3D12_RECT* pRects) const;
    void setViewports(uint32 numViewports, const D3D12_VIEWPORT* pViewports) const;
    void setScissorRects(uint32 numRects, const D3D12_RECT* pRects) const;

    [[nodiscard]] inline ID3D12GraphicsCommandList* getCommandList() const noexcept
    {
      return m_pCommandList.Get();
    }

    [[nodiscard]] bool resetCommandList(ID3D12CommandAllocator* allocator, ID3D12PipelineState* pipelineState);
    [[nodiscard]] bool resetAllocatorAndCommandList(CD3D12Pso& pso, uint64 lastCompletedFenceValue);
    [[nodiscard]] bool close();
    void setFenceValue(uint64 value) noexcept;

  private:
    bool isOpen() const;

    CD3D12CommandAllocator m_commandAllocator;
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> m_pCommandList = nullptr;
    bool m_bIsClosed                                                 = false;
    int32 m_id                                                       = -1;
  };
}
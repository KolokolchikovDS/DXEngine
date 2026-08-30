module;
#include <d3d12.h>
#include <nvrhi/d3d12.h>
export module Engine.Graphics.RHI.DX12.PipelineStats;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Constants;
import Engine.Foundation.RenderTypes;
import Engine.Graphics.RHI.DX12.CheckError;

namespace dx12
{
  export class CD3D12PipelineStats
  {
  public:
    explicit CD3D12PipelineStats(nvrhi::IDevice* device)
    {
      auto d3d12Device = (ID3D12Device*)device->getNativeObject(nvrhi::ObjectTypes::D3D12_Device);

      D3D12_QUERY_HEAP_DESC heapDesc = {};
      heapDesc.Count                 = 1;
      heapDesc.Type                  = D3D12_QUERY_HEAP_TYPE_PIPELINE_STATISTICS1;
      d3d12Device->CreateQueryHeap(&heapDesc, IID_PPV_ARGS(&m_queryHeap)) >> Check;

      uint64 bufferSize = sizeof(D3D12_QUERY_DATA_PIPELINE_STATISTICS1) * core::c_numFlyFrames;

      D3D12_RESOURCE_DESC resDesc = {};
      resDesc.Dimension           = D3D12_RESOURCE_DIMENSION_BUFFER;
      resDesc.Width               = bufferSize;
      resDesc.Height              = 1;
      resDesc.DepthOrArraySize    = 1;
      resDesc.MipLevels           = 1;
      resDesc.SampleDesc.Count    = 1;
      resDesc.Layout              = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
      
      D3D12_HEAP_PROPERTIES defaultHeapProps = {};
      defaultHeapProps.Type                  = D3D12_HEAP_TYPE_DEFAULT;

      d3d12Device->CreateCommittedResource(
          &defaultHeapProps,
          D3D12_HEAP_FLAG_NONE,
          &resDesc,
          D3D12_RESOURCE_STATE_COPY_DEST, 
          nullptr,
          IID_PPV_ARGS(&m_resultBuffer)
      ) >> Check;
      
      D3D12_HEAP_PROPERTIES readbackHeapProps = {};
      readbackHeapProps.Type                  = D3D12_HEAP_TYPE_READBACK;

      d3d12Device->CreateCommittedResource(
          &readbackHeapProps,
          D3D12_HEAP_FLAG_NONE,
          &resDesc,
          D3D12_RESOURCE_STATE_COPY_DEST,
          nullptr,
          IID_PPV_ARGS(&m_readbackBuffer)
      ) >> Check;
    }

    void begin(nvrhi::ICommandList* cmdList, size_t frameIndex)
    {
      readStats(frameIndex);

      if (auto d3d12CmdList = (ID3D12GraphicsCommandList*)cmdList->getNativeObject(nvrhi::ObjectTypes::D3D12_GraphicsCommandList))
        d3d12CmdList->BeginQuery(m_queryHeap.Get(), D3D12_QUERY_TYPE_PIPELINE_STATISTICS1, 0);
    }

    void end(nvrhi::ICommandList* cmdList, size_t frameIndex)
    {
      if (auto d3d12CmdList = (ID3D12GraphicsCommandList*)cmdList->getNativeObject(nvrhi::ObjectTypes::D3D12_GraphicsCommandList))
      {
        d3d12CmdList->EndQuery(m_queryHeap.Get(), D3D12_QUERY_TYPE_PIPELINE_STATISTICS1, 0);

        uint64 offset = frameIndex * sizeof(D3D12_QUERY_DATA_PIPELINE_STATISTICS1);
        
        d3d12CmdList->ResolveQueryData(
            m_queryHeap.Get(),
            D3D12_QUERY_TYPE_PIPELINE_STATISTICS1,
            0,
            1,
            m_resultBuffer.Get(),
            offset
        );
        
        D3D12_RESOURCE_BARRIER barrier = {};
        barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        barrier.Transition.pResource = m_resultBuffer.Get();
        barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
        barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
        barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        d3d12CmdList->ResourceBarrier(1, &barrier);
        
        d3d12CmdList->CopyBufferRegion(
            m_readbackBuffer.Get(),
            offset,
            m_resultBuffer.Get(),
            offset,
            sizeof(D3D12_QUERY_DATA_PIPELINE_STATISTICS1)
        );
        
        std::swap(barrier.Transition.StateBefore, barrier.Transition.StateAfter);
        d3d12CmdList->ResourceBarrier(1, &barrier);
      }
    }

    const core::PipelineStatistics& stats() const noexcept
    {
      return m_stats;
    }

  private:
    void readStats(size_t frameIndex)
    {
      if (m_frameCounter < core::c_numFlyFrames) 
      {
        ++m_frameCounter;
        return;
      }
      
      uint64 offset = frameIndex * sizeof(D3D12_QUERY_DATA_PIPELINE_STATISTICS1);

      D3D12_RANGE readRange                        = {offset, offset + sizeof(D3D12_QUERY_DATA_PIPELINE_STATISTICS1)};
      D3D12_QUERY_DATA_PIPELINE_STATISTICS1* pData = nullptr;

      if (SUCCEEDED(m_readbackBuffer->Map(0, &readRange, (void**)&pData)))
      {
 
        auto* statsData = reinterpret_cast<D3D12_QUERY_DATA_PIPELINE_STATISTICS1*>((uint8_t*)pData + offset);

        m_stats.IAVertices    = statsData->IAVertices;
        m_stats.IAPrimitives  = statsData->IAPrimitives;
        m_stats.VSInvocations = statsData->VSInvocations;
        m_stats.CInvocations  = statsData->CInvocations;
        m_stats.CPrimitives   = statsData->CPrimitives;
        m_stats.PSInvocations = statsData->PSInvocations;
        m_stats.CSInvocations = statsData->CSInvocations;
        m_stats.ASInvocations = statsData->ASInvocations;
        m_stats.MSInvocations = statsData->MSInvocations;
        m_stats.MSPrimitives  = statsData->MSPrimitives;

        D3D12_RANGE writeRange = {0, 0}; 
        m_readbackBuffer->Unmap(0, &writeRange);
      }
    }

    core::PipelineStatistics m_stats{};
    nvrhi::RefCountPtr<ID3D12QueryHeap> m_queryHeap;
    nvrhi::RefCountPtr<ID3D12Resource> m_resultBuffer;   
    nvrhi::RefCountPtr<ID3D12Resource> m_readbackBuffer;
    size_t m_frameCounter = 0;
  };
}
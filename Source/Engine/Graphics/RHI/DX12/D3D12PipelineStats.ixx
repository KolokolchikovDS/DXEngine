module;
#include <d3d12.h>
#include <nvrhi/d3d12.h>
export module Engine.Graphics.RHI.DX12.PipelineStats;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.Constants;
import Engine.Foundation.RenderTypes;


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
      heapDesc.Type                  = D3D12_QUERY_HEAP_TYPE_PIPELINE_STATISTICS;
      d3d12Device->CreateQueryHeap(&heapDesc, IID_PPV_ARGS(&m_queryHeap));

      uint64 bufferSize = sizeof(D3D12_QUERY_DATA_PIPELINE_STATISTICS1) * core::c_numFrameBuffers;
      bufferSize        = (bufferSize + 255) & ~255;

      D3D12_RESOURCE_DESC resDesc = {};
      resDesc.Dimension           = D3D12_RESOURCE_DIMENSION_BUFFER;
      resDesc.Width               = bufferSize;
      resDesc.Height              = 1;
      resDesc.DepthOrArraySize    = 1;
      resDesc.MipLevels           = 1;
      resDesc.SampleDesc.Count    = 1;
      resDesc.Layout              = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

      D3D12_HEAP_PROPERTIES heapProps = {};
      heapProps.Type                  = D3D12_HEAP_TYPE_READBACK;

      d3d12Device->CreateCommittedResource(
          &heapProps,
          D3D12_HEAP_FLAG_NONE,
          &resDesc,
          D3D12_RESOURCE_STATE_COPY_DEST,
          nullptr,
          IID_PPV_ARGS(&m_readbackBuffer)
          );
    }

    void begin(nvrhi::ICommandList* cmdList)
    {
      if (auto d3d12CmdList = (ID3D12GraphicsCommandList*)cmdList->getNativeObject(nvrhi::ObjectTypes::D3D12_GraphicsCommandList))
        d3d12CmdList->BeginQuery(m_queryHeap.Get(), D3D12_QUERY_TYPE_PIPELINE_STATISTICS, 0);
    }

    void end(nvrhi::ICommandList* cmdList, int32 frameIndex)
    {
      if (auto d3d12CmdList = (ID3D12GraphicsCommandList*)cmdList->getNativeObject(nvrhi::ObjectTypes::D3D12_GraphicsCommandList))
      {
        d3d12CmdList->EndQuery(m_queryHeap.Get(), D3D12_QUERY_TYPE_PIPELINE_STATISTICS, 0);

        d3d12CmdList->ResolveQueryData(
            m_queryHeap.Get(),
            D3D12_QUERY_TYPE_PIPELINE_STATISTICS,
            0,
            1,
            m_readbackBuffer.Get(),
            frameIndex
            );
      }
    }

    core::SPipelineStatistics getStats(int32 frameIndex)
    {
      if (m_frameCounter < 3)
        return {};

      uint64 offset = frameIndex * sizeof(D3D12_QUERY_DATA_PIPELINE_STATISTICS1);

      D3D12_RANGE readRange                        = {offset, offset + sizeof(D3D12_QUERY_DATA_PIPELINE_STATISTICS1)};
      D3D12_QUERY_DATA_PIPELINE_STATISTICS1* pData = nullptr;

       core::SPipelineStatistics result = {};

      if (SUCCEEDED(m_readbackBuffer->Map(0, &readRange, (void**)&pData)))
      {
        auto* statsData = reinterpret_cast<D3D12_QUERY_DATA_PIPELINE_STATISTICS1*>((uint8_t*)pData + offset);

        result.IAVertices    = statsData->IAVertices;
        result.IAPrimitives  = statsData->IAPrimitives;
        result.VSInvocations = statsData->VSInvocations;
        result.CInvocations  = statsData->CInvocations;
        result.CPrimitives   = statsData->CPrimitives;
        result.PSInvocations = statsData->PSInvocations;
        result.CSInvocations = statsData->CSInvocations;
        result.ASInvocations = statsData->ASInvocations;
        result.MSInvocations = statsData->MSInvocations;
        result.MSPrimitives  = statsData->MSPrimitives;

        D3D12_RANGE writeRange = {0, 0};
        m_readbackBuffer->Unmap(0, &writeRange);
      }

      ++m_frameCounter;
      return result;
    }

  private:
    nvrhi::RefCountPtr<ID3D12QueryHeap> m_queryHeap;
    nvrhi::RefCountPtr<ID3D12Resource> m_readbackBuffer;
    int m_frameCounter = 0;
  };
}
module;
#include <d3d12.h>
#include <nvrhi/d3d12.h>
export module Engine.Graphics.RHI.DX12.PipelineStats;

import Engine.Foundation.RenderTypes;

namespace dx12
{
  export class CD3D12PipelineStats
  {
  public:
    explicit CD3D12PipelineStats(nvrhi::IDevice* device);

    void begin(nvrhi::ICommandList* cmdList, size_t frameIndex);
    void end(nvrhi::ICommandList* cmdList, size_t frameIndex);

    const core::PipelineStatistics& stats() const noexcept
    {
      return m_stats;
    }

  private:
    void readStats(size_t frameIndex);

    core::PipelineStatistics m_stats{};
    nvrhi::RefCountPtr<ID3D12QueryHeap> m_queryHeap;
    nvrhi::RefCountPtr<ID3D12Resource> m_resultBuffer;
    nvrhi::RefCountPtr<ID3D12Resource> m_readbackBuffer;
    size_t m_frameCounter = 0;
  };
}
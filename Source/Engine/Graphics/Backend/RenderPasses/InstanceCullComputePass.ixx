module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Backend.InstanceCullPass;

import Engine.Graphics.Core.Types;
import Engine.Graphics.Resources.Buffers.Manager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;

namespace gfx
{
  export class CInstanceCullComputePass
  {
  public:
    bool init(nvrhi::IDevice*, const CGpuBuffersManager&);
    void execute(nvrhi::CommandListHandle, const RenderResources&, const RenderFrameCounts&);

     nvrhi::IBuffer* visibleInstancesBuffer() const { return m_visibleInstancesBuffer; }
     nvrhi::IBuffer* indirectArgsBuffer() const { return m_indirectArgsBuffer; }
     nvrhi::IBuffer* meshletCandidatesBuffer() const { return m_meshletCandidatesBuffer; }
     nvrhi::IBuffer* frameCountsBuffer() const { return m_frameCountsRawBuffer; }
    
  private:
    bool createShaders();
    bool createBindingLayout();
    bool createPipeline();
    bool createOutputBuffers();

    nvrhi::DeviceHandle m_device;
    const CGpuBuffersManager* m_buffersManager = nullptr;
    nvrhi::ShaderHandle m_computeShader;
    nvrhi::ComputePipelineHandle m_pipelineMain;
    nvrhi::BindingLayoutHandle m_bindingLayoutMainCS;

    nvrhi::BufferHandle m_visibleInstancesBuffer;
    nvrhi::BufferHandle m_meshletCandidatesBuffer;
    nvrhi::BufferHandle m_indirectArgsBuffer;
    nvrhi::BufferHandle m_frameCountsRawBuffer;

    nvrhi::ShaderHandle m_computeSubmitShader;
    nvrhi::BindingLayoutHandle m_bindingLayoutSubmit;
    nvrhi::ComputePipelineHandle m_pipelineSubmit;
  };
}
module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Backend.MeshletCullPass;

import Engine.Graphics.Core.Types;
import Engine.Graphics.Resources.Buffers.Manager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;

namespace gfx
{
  export class CMeshletCullComputePass
  {
  public:
    bool init(nvrhi::IDevice*, const CGpuBuffersManager&);
    void execute(
        nvrhi::CommandListHandle,
        const RenderResources&,
        nvrhi::BufferHandle visibleInstances,
        nvrhi::BufferHandle meshletCandidates,
        nvrhi::BufferHandle instanceCullIndirectArgs,
        nvrhi::BufferHandle frameCounters);

    nvrhi::IBuffer* visibleMeshletsBuffer() const { return m_visibleMeshletsBuffer; }
    nvrhi::IBuffer* indirectArgsBuffer() const { return m_indirectArgsBuffer; }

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

    nvrhi::BufferHandle m_visibleMeshletsBuffer;
    nvrhi::BufferHandle m_indirectArgsBuffer;

    nvrhi::ShaderHandle m_computeSubmitShader;
    nvrhi::BindingLayoutHandle m_bindingLayoutSubmit;
    nvrhi::ComputePipelineHandle m_pipelineSubmit;
  };
}
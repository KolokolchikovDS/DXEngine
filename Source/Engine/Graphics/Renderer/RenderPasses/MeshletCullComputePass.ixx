module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.MeshletCullPass;

import Engine.Graphics.Core.Types;
import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.InstanceCullPass;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;

namespace gfx
{
  export class CMeshletCullComputePass
  {
  public:
    bool init(nvrhi::IDevice*, const CRenderResourceManager&);
    void execute(
        nvrhi::CommandListHandle,
        const RenderResources&,
        const CInstanceCullComputePass&);

    nvrhi::IBuffer* visibleMeshletsBuffer() const { return m_visibleMeshletsBuffer; }
    nvrhi::IBuffer* indirectArgsBuffer() const { return m_indirectArgsBuffer; }

  private:
    bool createShaders();
    bool createBindingLayout();
    bool createPipeline();
    bool createOutputBuffers();

    nvrhi::DeviceHandle m_device;
    const CRenderResourceManager* m_buffersManager = nullptr;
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
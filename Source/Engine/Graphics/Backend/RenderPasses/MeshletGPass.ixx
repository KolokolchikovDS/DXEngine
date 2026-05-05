module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.Backend.MeshletGPass;

import Engine.Graphics.Core.Types;
import Engine.Graphics.Resources.Buffers.Manager;
import Engine.Graphics.Backend.InstanceCullPass;
import Engine.Graphics.Backend.MeshletCullPass;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;

namespace gfx
{
  export class CMeshletGPass
  {
  public:
    bool init(nvrhi::IDevice*, const nvrhi::FramebufferInfo&, const CGpuBuffersManager&);
    void resize();
    
    void execute(nvrhi::CommandListHandle, const RenderResources&, const CMeshletCullComputePass&, const CInstanceCullComputePass&);

  private:
    bool createShaders();
    bool createBindingLayout();
    bool createPipeline(const nvrhi::FramebufferInfo&);

    nvrhi::DeviceHandle m_device;
    const CGpuBuffersManager* m_buffersManager = nullptr;
    
    nvrhi::ShaderHandle m_meshShader;
    nvrhi::ShaderHandle m_pixelShader;
    
    nvrhi::MeshletPipelineHandle m_pipeline;
    nvrhi::BindingLayoutHandle m_bindingLayout;
  };
}
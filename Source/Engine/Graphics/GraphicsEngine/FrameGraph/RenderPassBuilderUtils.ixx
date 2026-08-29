module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RenderPassBuilderUtils;

import Engine.Graphics.RenderResourceManager;
import Engine.Graphics.RenderPass;
import Engine.Graphics.RenderPassDescription;


import Engine.Foundation.CoreTypes;
import Engine.Foundation.FileSystem;


namespace gfx
{
  export nvrhi::BindingLayoutHandle createBindingLayout(nvrhi::DeviceHandle, const CRenderResourceManager&, const CRenderPassDesc&);

  export nvrhi::BindingSetHandle createBindingSet(
      nvrhi::DeviceHandle,
      const CRenderResourceManager&,
      nvrhi::BindingLayoutHandle,
      const CRenderPassDesc&);

  export nvrhi::ComputePipelineHandle createComputePipeline(nvrhi::DeviceHandle, nvrhi::BindingLayoutHandle, const CRenderPassDesc&);

  export nvrhi::MeshletPipelineHandle createMeshletPipeline(
      nvrhi::DeviceHandle,
      nvrhi::BindingLayoutHandle,
      const CRenderPassDesc&,
      const nvrhi::FramebufferInfo&,
      const nvrhi::RenderState&,
      nvrhi::BindingLayoutHandle bindlessLayout = nullptr);

  export nvrhi::GraphicsPipelineHandle createGraphicPipeline(
      nvrhi::DeviceHandle,
      nvrhi::BindingLayoutHandle,
      const CRenderPassDesc&,
      const nvrhi::FramebufferInfo&,
      const nvrhi::RenderState&,
      nvrhi::BindingLayoutHandle bindlessLayout = nullptr);
}
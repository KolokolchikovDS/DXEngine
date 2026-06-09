export module Engine.Graphics.RenderPassRegistry;

import Engine.Graphics.FrameGraph;
import Engine.Graphics.RenderPassBuilder;

import Engine.Graphics.InstanceCullPassRegistry;
import Engine.Graphics.MeshletCullArgsPassRegistry;
import Engine.Graphics.MeshletCullPassRegistry;


 namespace gfx
{
  export void registerRenderPasses(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    registerInstanceCullPass(builder, frameGraph);
    registerMeshletCullArgsPass(builder, frameGraph);
    registerMeshletCullPass(builder, frameGraph);
  }
}
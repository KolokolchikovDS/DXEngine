export module Engine.Graphics.RenderPassRegistry;

import Engine.Graphics.FrameGraph;
import Engine.Graphics.RenderPassBuilder;

import Engine.Graphics.InstanceCullPassRegistry;
import Engine.Graphics.MeshletCullArgsPassRegistry;
import Engine.Graphics.MeshletCullPassRegistry;
import Engine.Graphics.MeshletDrawArgsPassRegistry;
import Engine.Graphics.MeshletDrawPassRegistry;
import Engine.Graphics.DebugDrawPassRegistry;
import Engine.Graphics.ScreenSpaceTextPassRegistry;
import Engine.Graphics.CompositePassRegistry;

 namespace gfx
{
  export void registerRenderPasses(const CRenderPassBuilder& builder, CFrameGraph& frameGraph)
  {
    registerInstanceCullPass(builder, frameGraph);
    registerMeshletCullArgsPass(builder, frameGraph);
    registerMeshletCullPass(builder, frameGraph);
    registerMeshletDrawArgsPass(builder, frameGraph);
    registerMeshletDrawPass(builder, frameGraph);
    //registerDebugDrawPass(builder, frameGraph);
   // registerScreenSpaceTextPass(builder, frameGraph);
    //registerCompositePass(builder, frameGraph);
  }
}
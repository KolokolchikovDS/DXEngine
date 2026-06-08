export module Engine.Graphics.RenderPassRegistry;

import Engine.Graphics.FrameGraph;
import Engine.Graphics.RenderPassBuilder;
import Engine.Graphics.RenderPassDescription;
import Engine.Graphics.RenderPassInstance;
import Engine.Graphics.RenderResourceManager;

import Engine.Graphics.Core.Types;

import Engine.Foundation.CoreTypes;


export namespace gfx
{
  void registerInstanceCullPass(const CRenderPassBuilder&, CFrameGraph&);
  void registerMeshletCullArgsPass(const CRenderPassBuilder&, CFrameGraph&);
  void registerMeshletCullPass(const CRenderPassBuilder&, CFrameGraph&);
  void registerMeshletDrawArgsPass(const CRenderPassBuilder&, CFrameGraph&);
  void registerMeshletDrawPass(const CRenderPassBuilder&, CFrameGraph&);
}
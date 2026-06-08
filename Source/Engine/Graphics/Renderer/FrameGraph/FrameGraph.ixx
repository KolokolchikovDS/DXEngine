module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.FrameGraph;

import Engine.Graphics.MeshletGPass;
import Engine.Graphics.ScreenSpaceTextPass;
import Engine.Graphics.CompositePass;
import Engine.Graphics.DebugDrawPass;
import Engine.Graphics.InstanceCullPass;
import Engine.Graphics.MeshletCullPass;
import Engine.Graphics.Core.Types;
import Engine.Graphics.RenderResourceManager;

import Engine.Graphics.RenderPass;
import Engine.Graphics.RenderPassInstance;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;


namespace gfx
{
  export class CFrameGraph
  {
  public:
    CFrameGraph(nvrhi::IDevice*, const nvrhi::FramebufferInfoEx&, const CRenderResourceManager&);
    void render(nvrhi::CommandListHandle, const RenderResources&, const RenderFrameCounts&);
    void resize();

    void addPass(ERenderPassInstance key, CRenderPass pass)
    {
      renderPasses.emplace(key, std::move(pass));
    }

  private:
    FHashFlatMap<ERenderPassInstance, CRenderPass> renderPasses;

    CInstanceCullComputePass m_instanceCull;
    CMeshletCullComputePass m_meshletCull;
    CMeshletGPass m_meshletGeo;
    CScreenSpaceTextPass m_ssText;
    CCompositePass m_composite;
    CDebugDrawPass m_debugDraw;
  };
}
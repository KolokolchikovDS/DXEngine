module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RenderGraph;

import Engine.Graphics.Backend.MeshletGPass;
import Engine.Graphics.Backend.ScreenSpaceTextPass;
import Engine.Graphics.Backend.CompositePass;
import Engine.Graphics.Backend.DebugDrawPass;
import Engine.Graphics.Backend.InstanceCullPass;
import Engine.Graphics.Backend.MeshletCullPass;
import Engine.Graphics.Core.Types;
import Engine.Graphics.Resources.Buffers.Manager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;


namespace gfx
{
  export class CRenderGraph
  {
  public:
    CRenderGraph(nvrhi::IDevice*, const nvrhi::FramebufferInfoEx&, const CGpuBuffersManager&);
    void render(nvrhi::CommandListHandle, const RenderResources&, const RenderFrameCounts&);
    void resize();

  private:
    CInstanceCullComputePass m_instanceCull;
    CMeshletCullComputePass m_meshletCull;
    CMeshletGPass m_meshletGeo;
    CScreenSpaceTextPass m_ssText;
    CCompositePass m_composite;
    CDebugDrawPass m_debugDraw;
  };
}
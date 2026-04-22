module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RenderGraph;

import Engine.Graphics.Backend.GeometryPass;
import Engine.Graphics.Backend.MeshletGPass;
import Engine.Graphics.Backend.ScreenSpaceTextPass;
import Engine.Graphics.Backend.CompositePass;
import Engine.Graphics.Backend.DebugDrawPass;
import Engine.Graphics.Backend.CullPass;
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

    void render(nvrhi::CommandListHandle, const SRenderResources&, const SRenderFrameContext&, uint32);

    void resize();

  private:
    CGeometryPass m_geoPass;
    CCullComputePass m_cullPass;
    CMeshletGPass m_meshletGPass;
    CScreenSpaceTextPass m_ssTextPass;
    CCompositePass m_compositePass;
    CDebugDrawPass m_debugDrawPass;
  };
}
module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RenderGraph;

import Engine.Graphics.GeometryPass;
import Engine.Graphics.MeshletGPass;
import Engine.Graphics.ScreenSpaceTextPass;
import Engine.Graphics.CompositePass;
import Engine.Graphics.Core.Types;
import Engine.Graphics.Resources.Buffers.Manager;
import Engine.Graphics.DebugDrawPass;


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
    CMeshletGPass m_meshletGPass;
    CScreenSpaceTextPass m_ssTextPass;
    CCompositePass m_compositePass;
    CDebugDrawPass m_debugDrawPass;
  };
}
module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.RenderGraph;

import Engine.Graphics.GeometryPass;
import Engine.Graphics.Core.Types;


import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;


namespace gfx
{
  export class CRenderGraph
  {
  public:
    CRenderGraph(nvrhi::IDevice*, const nvrhi::FramebufferInfo&);

    void render(nvrhi::IFramebuffer&, SMeshBuffers, nvrhi::BufferHandle, const FVector<SRenderItem>&, const SFrameConstants&);

    void resize();

  private:
    CGeometryPass m_geoPass;
  };
}
module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.IRenderPass;
import Engine.Foundation.CoreTypes;


namespace gfx
{
  export class IRenderPass
  {
    public:
    virtual ~IRenderPass() = default;

    virtual void init(nvrhi::IDevice*) = 0;
    virtual void resize(int32 width, int32 height) = 0;
    virtual void render(nvrhi::IFramebuffer*) = 0;
  };
}
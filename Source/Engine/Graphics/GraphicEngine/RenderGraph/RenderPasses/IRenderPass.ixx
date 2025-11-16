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

    virtual bool init(nvrhi::IDevice*, const nvrhi::FramebufferInfo&) = 0;
    virtual void resize() = 0;
    virtual void render(nvrhi::IFramebuffer&) = 0;
  };
}
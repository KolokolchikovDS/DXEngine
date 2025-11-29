module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GpuBuffersManager;

export import Engine.Graphics.GeometryManager;

import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;


namespace gfx
{
  export class CGpuBuffersManager
  {
  public:
    explicit CGpuBuffersManager(nvrhi::IDevice*);
    
    CGeometryManager& geometryManager() noexcept {return *m_geometryManager;}
    const CGeometryManager& geometryManager() const noexcept {return *m_geometryManager;}
    
  private:
    FUniquePtr<CGeometryManager> m_geometryManager;
  };
}
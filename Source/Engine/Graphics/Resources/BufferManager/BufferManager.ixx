module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.BufferManager;
export import Engine.Graphics.GeometryManager;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;


namespace gfx
{
  export class CBufferManager
  {
  public:
    explicit CBufferManager(nvrhi::IDevice*);
    
    CGeometryManager& geometryManager() noexcept {return *m_geometryManager;}
    const CGeometryManager& geometryManager() const noexcept {return *m_geometryManager;}
    
  private:
    FUniquePtr<CGeometryManager> m_geometryManager;
  };
}
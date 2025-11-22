module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.ResourceManager;
export import Engine.Graphics.GpuGeometryManager;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;


namespace gfx
{
  export class CResourceManager
  {
  public:
    explicit CResourceManager(nvrhi::IDevice*);
    
    CGpuGeometryManager& allocatedMeshManager() noexcept {return *m_meshManager;}
    const CGpuGeometryManager& allocatedMeshManager() const noexcept {return *m_meshManager;}
    
  private:
    FUniquePtr<CGpuGeometryManager> m_meshManager;
  };
}
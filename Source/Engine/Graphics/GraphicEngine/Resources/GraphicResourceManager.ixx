module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.ResourceManager;
export import Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.CoreTypes;


namespace gfx
{
  export class CResourceManager
  {
  public:
    explicit CResourceManager(nvrhi::IDevice*);
    
    CAllocatedMeshManager& allocatedMeshManager() noexcept {return *m_meshManager;}
    const CAllocatedMeshManager& allocatedMeshManager() const noexcept {return *m_meshManager;}
    
  private:
    FUniquePtr<CAllocatedMeshManager> m_meshManager;
  };
}
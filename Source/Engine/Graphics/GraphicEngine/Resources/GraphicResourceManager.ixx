module;
#include <nvrhi/nvrhi.h>
export module Engine.Graphics.GraphicsEngine.ResourceManager;
export import Engine.Graphics.GraphicsEngine.AllocatedMeshManager;
import Engine.Foundation.AssetTypes;
import Engine.Foundation.CoreTypes;
import <optional>;


namespace gfx
{
  export class CResourceManager
  {
  public:
    explicit CResourceManager(nvrhi::IDevice*);

    std::optional<CAllocatedMeshHandle> registerMesh(const SMeshRawData&);
    

    CAllocatedMeshManager& allocatedMeshManager() noexcept {return *m_meshManager;}
    const CAllocatedMeshManager& allocatedMeshManager() const noexcept {return *m_meshManager;}
    
  private:
    FUniquePtr<CAllocatedMeshManager> m_meshManager;
  };
}
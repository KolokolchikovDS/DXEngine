export module Engine.Runtime.Assets.Manager;
export import Engine.Runtime.Assets.MeshManager;

import Engine.Graphics.Resources.Buffers.GpuMesh;

import Engine.Foundation.CoreTypes;

namespace asset
{
  export class CAssetManager
  {
  public:
    explicit CAssetManager(gfx::CGpuMeshBuffer&);
    
    CMeshManager& meshManager();
    const CMeshManager& meshManager() const;
  
  private:
    FUniquePtr<CMeshManager> m_meshManager;
  };
}
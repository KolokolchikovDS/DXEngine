export module Engine.Runtime.Assets.Manager;
export import Engine.Runtime.Assets.MeshManager;
import Engine.Graphics.GraphicsEngine.ResourceManager;
import Engine.Foundation.CoreTypes;

namespace asset
{
  class CAssetManager
  {
  public:
    explicit CAssetManager(gfx::CResourceManager&);



  private:
    FUniquePtr<CMeshManager> m_meshManager;
  };
}
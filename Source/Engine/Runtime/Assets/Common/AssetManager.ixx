export module Engine.Runtime.Assets.Manager;
import Engine.Runtime.Assets.PrimitiveMeshManager;
import Engine.Graphics.GraphicsEngine.ResourceManager;
import Engine.Foundation.CoreTypes;

namespace asset
{
  class CAssetManager
  {
  public:
    explicit CAssetManager(gfx::CResourceManager&);

  private:
    FUniquePtr<CPrimitiveMeshManager> m_primitiveMeshManager;
  };
}
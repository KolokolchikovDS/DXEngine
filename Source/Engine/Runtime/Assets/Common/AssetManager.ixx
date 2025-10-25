export module Engine.Runtime.Assets.Manager;
export import Engine.Runtime.Assets.PrimitiveMeshManager;
import Engine.Graphics.GraphicsEngine.ResourceManager;
import Engine.Foundation.CoreTypes;

namespace asset
{
  class CAssetManager
  {
  public:
    explicit CAssetManager(gfx::CResourceManager&);

    CPrimitiveMeshManager& primitiveMeshManager() noexcept;
    const CPrimitiveMeshManager& primitiveMeshManager() const noexcept;

  private:
    FUniquePtr<CPrimitiveMeshManager> m_primitiveMeshManager;
  };
}
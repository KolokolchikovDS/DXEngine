export module Engine.Runtime.Assets.Manager;

export import Engine.Runtime.Assets.MeshManager;
import Engine.Runtime.Assets.Glyph.Manager;

import Engine.Graphics.Resources.Buffers.GpuMesh;

import Engine.Foundation.CoreTypes;

namespace asset
{
  export class CAssetManager
  {
  public:
    explicit CAssetManager(gfx::CGpuMeshBuffer& resourceManager)
      : m_meshManager{resourceManager}
    {
    }

    CMeshManager& meshManager()
    {
      return m_meshManager;
    }

    const CMeshManager& meshManager() const
    {
      return m_meshManager;
    }

  private:
    CMeshManager m_meshManager;
    CGlyphManager m_glyphManager;
  };
}
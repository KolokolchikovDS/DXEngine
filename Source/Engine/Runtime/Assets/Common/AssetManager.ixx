export module Engine.Runtime.Assets.Manager;

export import Engine.Runtime.Assets.MeshManager;
import Engine.Runtime.Assets.Font.Manager;

import Engine.Graphics.Resources.Buffers.Manager;


import Engine.Foundation.CoreTypes;

namespace asset
{
  export class CAssetManager
  {
  public:
    explicit CAssetManager(gfx::CGpuBuffersManager& resourceManager)
      : m_meshManager{resourceManager.meshBuffer()},
        m_fontManager{resourceManager.textBuffers()}
    {
    }

    CMeshManager& meshManager() noexcept { return m_meshManager; }
    const CMeshManager& meshManager() const noexcept { return m_meshManager; }

    CFontManager& fontManager() noexcept { return m_fontManager; }
    const CFontManager& fontManager() const noexcept { return m_fontManager; }

  private:
    CMeshManager m_meshManager;
    CFontManager m_fontManager;
  };
}
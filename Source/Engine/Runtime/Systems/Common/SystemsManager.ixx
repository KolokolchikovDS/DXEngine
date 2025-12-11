export module Engine.Runtime.Systems.Manager;

import Engine.Runtime.Systems.Transform;
import Engine.Runtime.Systems.Camera;
import Engine.Runtime.Systems.Render;

import Engine.Graphics.InstanceDataManager;

import Engine.Foundation.CoreTypes;


namespace sys
{
  export class CSystemsManager
  {
  public:
    explicit CSystemsManager(gfx::CInstanceDataManager& instanceDataManager)
    {
      m_transformSystem = makeUniquePtr<CTransformSystem>(instanceDataManager);
      m_cameraSystem    = makeUniquePtr<CCameraSystem>();
      m_renderSystem    = makeUniquePtr<CRenderSystem>();
    }

    CSystemsManager(const CSystemsManager&)            = delete;
    CSystemsManager& operator=(const CSystemsManager&) = delete;

    void update() { m_transformSystem->updateDirtyInstanceData(); }

    CTransformSystem* transformSystem() noexcept { return m_transformSystem.get(); }
    CCameraSystem* cameraSystem() noexcept { return m_cameraSystem.get(); }
    CRenderSystem* renderSystem() noexcept { return m_renderSystem.get(); }

    const CTransformSystem* transformSystem() const noexcept { return m_transformSystem.get(); }
    const CCameraSystem* cameraSystem() const noexcept { return m_cameraSystem.get(); }
    const CRenderSystem* renderSystem() const noexcept { return m_renderSystem.get(); }

  private:
    FUniquePtr<CTransformSystem> m_transformSystem;
    FUniquePtr<CCameraSystem> m_cameraSystem;
    FUniquePtr<CRenderSystem> m_renderSystem;
  };
}
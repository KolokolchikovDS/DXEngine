export module Engine.Runtime.Systems.Manager;

import Engine.Runtime.Systems.Movement;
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
      m_movementSystem = makeUniquePtr<CMovementSystem>(instanceDataManager);
      m_cameraSystem = makeUniquePtr<CCameraSystem>();
      m_renderSystem = makeUniquePtr<CRenderSystem>();
    }

    CSystemsManager(const CSystemsManager&)            = delete;
    CSystemsManager& operator=(const CSystemsManager&) = delete;

    void update(float dt) noexcept { m_movementSystem->update(dt); }

    CMovementSystem* movementSystem() noexcept { return m_movementSystem.get(); }
    CCameraSystem* cameraSystem() noexcept { return m_cameraSystem.get(); }
    CRenderSystem* renderSystem() noexcept { return m_renderSystem.get(); }

  private:
    FUniquePtr<CMovementSystem> m_movementSystem;
    FUniquePtr<CCameraSystem> m_cameraSystem;
    FUniquePtr<CRenderSystem> m_renderSystem;
  };
}
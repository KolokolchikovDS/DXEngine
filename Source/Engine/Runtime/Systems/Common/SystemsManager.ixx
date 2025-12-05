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
      : m_instanceDataManager{instanceDataManager}
    {
    }

    void update(float dt) noexcept
    {
      m_movementSystem.update(dt);
    }

    CMovementSystem& movementSystem() noexcept { return m_movementSystem; }
    CCameraSystem& cameraSystem() noexcept { return m_cameraSystem; }
    CRenderSystem& renderSystem() noexcept { return m_renderSystem; }

  private:
    CMovementSystem m_movementSystem;
    CCameraSystem m_cameraSystem;
    CRenderSystem m_renderSystem;

    gfx::CInstanceDataManager& m_instanceDataManager;
  };
}
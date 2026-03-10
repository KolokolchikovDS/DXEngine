export module Engine.Runtime.Gameplay.Systems.Manager;

import Engine.Runtime.Gameplay.Systems.Transform;
import Engine.Runtime.Gameplay.Systems.Camera;
import Engine.Runtime.Gameplay.Systems.Render;
import Engine.Runtime.Gameplay.Systems.Tick;

import Engine.Runtime.Input.Controller;

import Engine.Foundation.CoreTypes;


namespace gameplay
{
  export class CSystemsManager
  {
  public:
    explicit CSystemsManager(const input::CInputController& inputController)
    {
      m_tickSystem      = makeUniquePtr<CTickSystem>();
      m_transformSystem = makeUniquePtr<CTransformSystem>();
      
      m_cameraSystem    = makeUniquePtr<CCameraSystem>();
      m_renderSystem    = makeUniquePtr<CRenderSystem>();
    }

    CSystemsManager(const CSystemsManager&)                = delete;
    CSystemsManager& operator=(const CSystemsManager&)     = delete;
    CSystemsManager(CSystemsManager&&) noexcept            = delete;
    CSystemsManager& operator=(CSystemsManager&&) noexcept = delete;

    void update(float dt)
    {
      m_tickSystem->update(dt);
      m_transformSystem->update(dt);
    }

    CTickSystem& tickSystem() noexcept { return *m_tickSystem; }
    CTransformSystem& transformSystem() noexcept { return *m_transformSystem; }
    CCameraSystem& cameraSystem() noexcept { return *m_cameraSystem; }
    CRenderSystem& renderSystem() noexcept { return *m_renderSystem; }

    const CTickSystem& tickSystem() const noexcept { return *m_tickSystem; }
    const CTransformSystem& transformSystem() const noexcept { return *m_transformSystem; }
    const CCameraSystem& cameraSystem() const noexcept { return *m_cameraSystem; }
    const CRenderSystem& renderSystem() const noexcept { return *m_renderSystem; }

  private:
    //updatable systems
    FUniquePtr<CTickSystem> m_tickSystem;
    FUniquePtr<CTransformSystem> m_transformSystem;
    
    // static systems
    FUniquePtr<CCameraSystem> m_cameraSystem;
    FUniquePtr<CRenderSystem> m_renderSystem;
  };
}
export module Engine.Runtime.Systems.Manager;

import Engine.Runtime.Systems.Transform;
import Engine.Runtime.Systems.Camera;
import Engine.Runtime.Systems.Render;
import Engine.Runtime.Systems.Input;
import Engine.Runtime.Systems.Tick;

import Engine.Graphics.InstanceDataManager;

import Engine.Foundation.CoreTypes;


namespace sys
{
  export class CSystemsManager
  {
  public:
    explicit CSystemsManager(gfx::CInstanceDataManager& instanceDataManager)
    {
      m_tickSystem      = makeUniquePtr<CTickSystem>();
      m_transformSystem = makeUniquePtr<CTransformSystem>(instanceDataManager);
      m_cameraSystem    = makeUniquePtr<CCameraSystem>();
      m_renderSystem    = makeUniquePtr<CRenderSystem>();
      m_inputSystem     = makeUniquePtr<CInputSystem>();
    }

    CSystemsManager(const CSystemsManager&)                = delete;
    CSystemsManager& operator=(const CSystemsManager&)     = delete;
    CSystemsManager(CSystemsManager&&) noexcept            = delete;
    CSystemsManager& operator=(CSystemsManager&&) noexcept = delete;

    void update(float dt)
    {
      m_tickSystem->update(dt);
      m_transformSystem->update(dt);
      m_transformSystem->updateDirtyInstanceData();
    }

    CTickSystem& tickSystem() noexcept { return *m_tickSystem; }
    CTransformSystem& transformSystem() noexcept { return *m_transformSystem; }
    CCameraSystem& cameraSystem() noexcept { return *m_cameraSystem; }
    CRenderSystem& renderSystem() noexcept { return *m_renderSystem; }
    CInputSystem& inputSystem() noexcept { return *m_inputSystem; }

    const CTickSystem& tickSystem() const noexcept { return *m_tickSystem; }
    const CTransformSystem& transformSystem() const noexcept { return *m_transformSystem; }
    const CCameraSystem& cameraSystem() const noexcept { return *m_cameraSystem; }
    const CRenderSystem& renderSystem() const noexcept { return *m_renderSystem; }
    const CInputSystem& inputSystem() const noexcept { return *m_inputSystem; }

  private:
    FUniquePtr<CTickSystem> m_tickSystem;
    FUniquePtr<CTransformSystem> m_transformSystem;
    FUniquePtr<CCameraSystem> m_cameraSystem;
    FUniquePtr<CRenderSystem> m_renderSystem;
    FUniquePtr<CInputSystem> m_inputSystem;
  };
}
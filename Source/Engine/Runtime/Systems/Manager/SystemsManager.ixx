export module Engine.Runtime.Systems.Manager;
import Engine.Runtime.Systems.Movement;
import Engine.Runtime.Systems.Camera;
import Engine.Runtime.Systems.DrawingInfo;
import Engine.Foundation.CoreTypes;


namespace sys
{
  export class CSystemsManager
  {
  public:
    CSystemsManager() = default;

    void update(float dt) noexcept
    {
      m_movementSystem.update(dt);
    }

    CMovementSystem& movementSystem() noexcept { return m_movementSystem; }
    CCameraSystem& cameraSystem() noexcept { return m_cameraSystem; }
    CRenderSystem& renderSystem() noexcept { return m_drawingInfoSystem; }

  private:
    CMovementSystem m_movementSystem;
    CCameraSystem m_cameraSystem;
    CRenderSystem m_drawingInfoSystem;
  };
}
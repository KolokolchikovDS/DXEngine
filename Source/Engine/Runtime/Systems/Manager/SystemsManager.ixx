export module Engine.Runtime.Systems.Manager;
import Engine.Runtime.Systems.Movement;

namespace sys
{
  class CSystemsManager
  {
  public:
    CSystemsManager() = default;

    void update(float dt) noexcept
    {
      m_movementSystem.update(dt);
    }

  private:
    CMovementSystem m_movementSystem;
  };
}
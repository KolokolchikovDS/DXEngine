export module Engine.Runtime.Scene;
import Engine.Runtime.GameObject;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;
import Engine.Runtime.Systems.Manager;

namespace scene
{
  export class CScene
  {
  public:
    CScene()
    {
      m_systems = makeUniquePtr<sys::CSystemsManager>();
    }

    void update(float dt) noexcept
    {
      m_systems->update(dt);
    }

  private:
    FHashFlatMap<EntityId, object::CGameObject> m_gameObjects;
    FUniquePtr<sys::CSystemsManager> m_systems;
  };
}
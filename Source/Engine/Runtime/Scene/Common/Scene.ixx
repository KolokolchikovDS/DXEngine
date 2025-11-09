export module Engine.Runtime.Scene;
import Engine.Runtime.GameObject;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;

namespace scene
{
  export class CScene
  {
  public:
    CScene() = default;
      
  private:
    FHashFlatMap<EntityId, object::CGameObject> m_gameObjects;
  };
}
export module Engine.Runtime.Scene;
import Engine.Runtime.GameObject;
import Engine.Foundation.CoreTypes;

namespace scene
{
  export class CScene
  {
  public:
    CScene()
    { }
      
  private:
    FHashFlatMap<EntityId, object::CGameObject> m_gameObjects;
  };
}
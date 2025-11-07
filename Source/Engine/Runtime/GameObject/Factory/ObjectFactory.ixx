export module Engine.Runtime.ObjectFactory;
import Engine.Foundation.EntityIdGenerator;
import Engine.Runtime.GameObject;

namespace object
{
    export CGameObject createGameObject()
    {
      return CGameObject{generateEntityId()};
    }
}
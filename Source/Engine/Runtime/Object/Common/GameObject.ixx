export module Engine.Runtime.GameObject;
import Engine.Runtime.GameObject.TransformComp;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;
import <optional>;

namespace object
{
  class CGameObject : core::CEntity
  {
  public:
    explicit CGameObject(EntityId);

    void attachTransformComponent(CTransformComp);

  private:
    std::optional<CTransformComp> m_transformComp;
  };
}
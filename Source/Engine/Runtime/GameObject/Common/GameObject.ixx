export module Engine.Runtime.GameObject;
import Engine.Runtime.GameObject.ComponentsExport;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;
import <optional>;

namespace object
{
  export class CGameObject
  {
  public:
    explicit CGameObject(EntityId);

    EntityId id() const noexcept { return m_id; }

    void attachTransformComponent(CMovementComponent);
    void attachRenderComponent(CRenderComponent);

    bool haveTransformComponent() const noexcept;
    bool haveRenderComponent() const noexcept;


    template <typename TSelf>
    auto transformComponent(this TSelf&& self) noexcept
    {
      return self.m_transformComp.has_value() ? &self.m_transformComp.value() : nullptr;
    }

    template <typename TSelf>
    auto renderComponent(this TSelf&& self) noexcept
    {
      return self.m_renderComp.has_value() ? &self.m_renderComp.value() : nullptr;
    }

  private:
    EntityId m_id;
    std::optional<CMovementComponent> m_transformComp;
    std::optional<CRenderComponent> m_renderComp;
  };
}
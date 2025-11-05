export module Engine.Runtime.GameObject;
import Engine.Runtime.GameObject.ComponentsExport;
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
    void attachRenderComponent(CRenderComp);

    bool haveTransformComponent() const noexcept;
    bool haveRenderComponent() const noexcept;


    template <typename Self>
    auto transformComponent(this Self&& self) noexcept
    {
      return std::forward<Self>(self).m_transformComp.has_value() ? &std::forward<Self>(self).m_transformComp.value() : nullptr;
    }

    template <typename Self>
    auto renderComponent(this Self&& self) noexcept
    {
      return std::forward<Self>(self).m_renderComp.has_value() ? &std::forward<Self>(self).m_renderComp.value() : nullptr;
    }

  private:
    std::optional<CTransformComp> m_transformComp;
    std::optional<CRenderComp> m_renderComp;
  };

  void func()
  {
    CGameObject obj{1};
    auto pTrans = obj.transformComponent();

    const CGameObject obj1{1};
    auto pTrans1 = obj1.transformComponent();
  }
  
}


export module Engine.Runtime.Gameplay.GameObject;
export import :ComponentContainer;

export import Engine.Runtime.Gameplay.Components.Export;
import Engine.Runtime.Assets.MeshManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;
import Engine.Foundation.Math;
import Engine.Foundation.InstanceId;
import Engine.Foundation.Logger;

import <functional>;


namespace gameplay
{
  export class CGameObject
  {
  public:
    explicit CGameObject(gameplay::CSystemsManager* pManager)
      : m_id{core::CObjectId{}},
        m_components{m_id, pManager}
    {
    }

    CGameObject(const CGameObject&)            = delete;
    CGameObject& operator=(const CGameObject&) = delete;

    CGameObject(CGameObject&& rhs) noexcept
      : m_id{std::exchange(rhs.m_id, core::CObjectId::invalid())},
        m_components{std::exchange(rhs.m_components, CComponentContainer{core::CObjectId{}, nullptr})}
    {
    }

    CGameObject& operator=(CGameObject&& rhs) noexcept
    {
      m_id         = std::exchange(rhs.m_id, core::CObjectId::invalid());
      m_components = std::exchange(rhs.m_components, CComponentContainer{core::CObjectId{}, nullptr});
      return *this;
    }

    core::CObjectId id() const noexcept { return m_id; }

    CComponentContainer& components() noexcept { return m_components; }
    const CComponentContainer& components() const noexcept { return m_components; }

  private:
    core::CObjectId m_id = core::CObjectId::invalid();
    CComponentContainer m_components;
  };
}
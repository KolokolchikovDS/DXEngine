export module Engine.Runtime.GameObject;
export import :ComponentContainer;

export import Engine.Runtime.GameObject.ComponentsExport;
import Engine.Runtime.Assets.MeshManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;
import Engine.Foundation.Math;
import Engine.Foundation.InstanceId;
import Engine.Foundation.Logger;

import <atomic>;

namespace object
{
  export class CGameObject
  {
  public:
    explicit CGameObject(sys::CSystemsManager* pManager)
      : m_components{pManager},
        m_id{core::CObjectId{}}
    {
    }

    CGameObject(const CGameObject&)            = delete;
    CGameObject& operator=(const CGameObject&) = delete;

    CGameObject(CGameObject&& rhs) noexcept
      : m_components{std::move(rhs.m_components)},
        m_id{rhs.m_id}
    {
      rhs.m_id = core::CObjectId::invalid();
    }

    CGameObject& operator=(CGameObject&& rhs) noexcept
    {
      m_components = std::move(rhs.m_components);
      m_id         = std::exchange(rhs.m_id, core::CObjectId::invalid());
      return *this;
    }

    core::CObjectId id() const noexcept { return m_id; }

    void createMovementComponent(
        const Vec3& pos   = Vec3::zero(),
        const Rot& rot    = Rot::zero(),
        const Vec3& scale = Vec3::one())
    {
      m_components.createMovementComponent(m_id, pos, rot, scale);
    }

    void createRenderComponent(const core::SMeshDrawingInfo& item)
    {
      auto pMoveComp = m_components.movementComponent();
      if (pMoveComp)
        m_components.createRenderComponent(m_id, item, pMoveComp->instanceId());
      else
        logError("Fail to getting a movement component, when render component creating");
    }

    void createPerspectiveCameraComponent(const sys::SPerspectiveCameraInfo& info, bool isMainCamera = false)
    {
      m_components.createPerspectiveCameraComponent(m_id, info, isMainCamera);
    }

    void createOrthographicCameraComponent(const sys::SOrthographicCameraInfo& info, bool isMainCamera = false)
    {
      m_components.createOrthographicCameraComponent(m_id, info, isMainCamera);
    }

    CComponentContainer& components() noexcept { return m_components; }
    const CComponentContainer& components() const noexcept { return m_components; }

  private:
    CComponentContainer m_components;
    core::CObjectId m_id = core::CObjectId::invalid();
  };
}
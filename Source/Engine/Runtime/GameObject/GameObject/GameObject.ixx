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

import <functional>;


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
      : m_components{std::exchange(rhs.m_components, CComponentContainer{nullptr})},
        m_id{std::exchange(rhs.m_id, core::CObjectId::invalid())}
    { }
    
    CGameObject& operator=(CGameObject&& rhs) noexcept
    {
      m_components = std::exchange(rhs.m_components, CComponentContainer{nullptr});
      m_id         = std::exchange(rhs.m_id, core::CObjectId::invalid());
      return *this;
    }
    core::CObjectId id() const noexcept { return m_id; }

    // TODO: move components creation to the CComponentContainer
    void createTickComponent(TickFunction func)
    {
      m_components.createTickComponent(m_id, std::move(func));
    }
    // TODO: move components creation to the CComponentContainer
    void createMovementComponent(const Transform& transform)
    {
      m_components.createMovementComponent(transform);
    }
    // TODO: move components creation to the CComponentContainer
    void createRenderComponent(const asset::CMeshAsset* pMeshAsset)
    {
      if (auto pMoveComp = m_components.transformComponent(); pMoveComp)
        m_components.createRenderComponent(pMeshAsset, pMoveComp->instanceId());
      else
      {
        createMovementComponent(Transform{});
        pMoveComp = m_components.transformComponent();
        m_components.createRenderComponent(pMeshAsset, pMoveComp->instanceId());
      }
    }
    // TODO: move components creation to the CComponentContainer
    void createPerspectiveCameraComponent(const sys::SPerspectiveCameraInfo& info, bool isMainCamera = false)
    {
      m_components.createPerspectiveCameraComponent(m_id, info, isMainCamera);
    }
    // TODO: move components creation to the CComponentContainer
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
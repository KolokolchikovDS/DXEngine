export module Engine.Runtime.GameObject:ComponentContainer;

import Engine.Runtime.Systems.Manager;
import Engine.Runtime.GameObject.ComponentsExport;
import Engine.Runtime.Assets.MeshManager;
import Engine.Runtime.Systems.Render;
import Engine.Runtime.Systems.Camera;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;
import Engine.Foundation.IdExport;
import Engine.Foundation.InstanceId;

import <variant>;


namespace object
{
  export class CComponentContainer
  {
  public:
    explicit CComponentContainer(sys::CSystemsManager* manager)
      : m_systemManager(manager)
    {
    }

    CComponentContainer(const CComponentContainer&)            = delete;
    CComponentContainer& operator=(const CComponentContainer&) = delete;

    CComponentContainer(CComponentContainer&& rhs) noexcept
      : m_movementComponentSlot{std::move(rhs.m_movementComponentSlot)},
        m_renderComponentSlot{std::move(rhs.m_renderComponentSlot)},
        m_cameraComponentSlot{std::move(rhs.m_cameraComponentSlot)},
        m_lightComponentSlot{std::move(rhs.m_lightComponentSlot)},
        m_systemManager{rhs.m_systemManager}
    {
    }

    CComponentContainer& operator=(CComponentContainer&& rhs) noexcept
    {
      m_movementComponentSlot = std::exchange(rhs.m_movementComponentSlot, nullptr);
      m_renderComponentSlot   = std::exchange(rhs.m_renderComponentSlot, nullptr);
      m_cameraComponentSlot   = std::exchange(rhs.m_cameraComponentSlot, nullptr);
      m_lightComponentSlot    = std::exchange(rhs.m_lightComponentSlot, nullptr);
      m_systemManager         = rhs.m_systemManager;
      return *this;
    }

    ~CComponentContainer() = default;

    void createMovementComponent(
        core::CObjectId ownerId,
        const Vec3& pos   = Vec3::zero(),
        const Rot& rot    = Rot::zero(),
        const Vec3& scale = Vec3::one())
    {
      m_movementComponentSlot = makeUniquePtr<CMovementComponent>(ownerId, m_systemManager->transformSystem(), pos, rot, scale);
    }

    void createRenderComponent(
        core::CObjectId ownerId,
        const core::SMeshDrawingInfo& item,
        core::CInstanceId instanceId,
        bool m_isVisible             = true,
        core::EAlphaMode m_alphaMode = core::EAlphaMode::Opaque)
    {
      m_renderComponentSlot = makeUniquePtr<CRenderComponent>(
          ownerId,
          m_systemManager->renderSystem(),
          item,
          instanceId,
          m_isVisible,
          m_alphaMode);
    }

    void createPerspectiveCameraComponent(core::CObjectId ownerId, const sys::SPerspectiveCameraInfo& info, bool isMainCamera = false)
    {
      m_cameraComponentSlot = makeUniquePtr<CCameraComponent>(ownerId, *m_systemManager->cameraSystem(), info, isMainCamera);
    }

    void createOrthographicCameraComponent(core::CObjectId ownerId, const sys::SOrthographicCameraInfo& info, bool isMainCamera = false)
    {
      m_cameraComponentSlot = makeUniquePtr<CCameraComponent>(ownerId, *m_systemManager->cameraSystem(), info, isMainCamera);
    }

    // TODO: createLightComponent

    const CMovementComponent* movementComponent() const { return m_movementComponentSlot.get(); }
    const CRenderComponent* renderComponent() const { return m_renderComponentSlot.get(); }
    const CCameraComponent* cameraComponent() const { return m_cameraComponentSlot.get(); }
    const CLightComponent* lightComponent() const { return m_lightComponentSlot.get(); }
    CMovementComponent* movementComponent() { return m_movementComponentSlot.get(); }
    CRenderComponent* renderComponent() { return m_renderComponentSlot.get(); }
    CCameraComponent* cameraComponent() { return m_cameraComponentSlot.get(); }
    CLightComponent* lightComponent() { return m_lightComponentSlot.get(); }

  private:
    FUniquePtr<CMovementComponent> m_movementComponentSlot;
    FUniquePtr<CRenderComponent> m_renderComponentSlot;
    FUniquePtr<CCameraComponent> m_cameraComponentSlot;
    FUniquePtr<CLightComponent> m_lightComponentSlot;

    sys::CSystemsManager* m_systemManager;
  };
}
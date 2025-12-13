export module Engine.Runtime.GameObject:ComponentContainer;

import Engine.Runtime.GameObject.ComponentsExport;

import Engine.Runtime.Systems.Export;

import Engine.Runtime.Assets.MeshManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.Math;
import Engine.Foundation.IdExport;
import Engine.Foundation.InstanceId;

import <functional>;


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
      : m_tickComponentSlot{std::exchange(rhs.m_tickComponentSlot, nullptr)},
        m_transformComponentSlot{std::exchange(rhs.m_transformComponentSlot, nullptr)},
        m_renderComponentSlot{std::exchange(rhs.m_renderComponentSlot, nullptr)},
        m_cameraComponentSlot{std::exchange(rhs.m_cameraComponentSlot, nullptr)},
        m_lightComponentSlot{std::exchange(rhs.m_lightComponentSlot, nullptr)},
        m_inputComponentSlot(std::exchange(rhs.m_inputComponentSlot, nullptr)),
        m_systemManager{rhs.m_systemManager}
    {
    }

    CComponentContainer& operator=(CComponentContainer&& rhs) noexcept
    {
      m_tickComponentSlot      = std::exchange(rhs.m_tickComponentSlot, nullptr);
      m_transformComponentSlot = std::exchange(rhs.m_transformComponentSlot, nullptr);
      m_renderComponentSlot    = std::exchange(rhs.m_renderComponentSlot, nullptr);
      m_cameraComponentSlot    = std::exchange(rhs.m_cameraComponentSlot, nullptr);
      m_lightComponentSlot     = std::exchange(rhs.m_lightComponentSlot, nullptr);
      m_inputComponentSlot     = std::exchange(rhs.m_inputComponentSlot, nullptr);
      m_systemManager          = rhs.m_systemManager;
      return *this;
    }

    ~CComponentContainer() = default;

    void createTickComponent(core::CObjectId ownerId, TickFunc tick)
    {
      if (!m_tickComponentSlot)
        m_tickComponentSlot = makeUniquePtr<CTickComponent>(ownerId, m_systemManager->tickSystem(), std::move(tick));
    }

    void createMovementComponent(const Transform& transform)
    {
      if (!m_transformComponentSlot)
        m_transformComponentSlot = makeUniquePtr<CTransformComponent>(m_systemManager->transformSystem(), transform);
    }

    void createRenderComponent(
        core::CObjectId ownerId,
        const core::SMeshDrawingInfo& item,
        core::CInstanceId instanceId,
        bool m_isVisible             = true,
        core::EAlphaMode m_alphaMode = core::EAlphaMode::Opaque)
    {
      if (!m_renderComponentSlot)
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
      if (!m_cameraComponentSlot)
        m_cameraComponentSlot = makeUniquePtr<CCameraComponent>(ownerId, *m_systemManager->cameraSystem(), info, isMainCamera);
    }

    void createOrthographicCameraComponent(core::CObjectId ownerId, const sys::SOrthographicCameraInfo& info, bool isMainCamera = false)
    {
      if (!m_cameraComponentSlot)
        m_cameraComponentSlot = makeUniquePtr<CCameraComponent>(ownerId, *m_systemManager->cameraSystem(), info, isMainCamera);
    }

    // TODO: createLightComponent

    void createInputComponent()
    {
      if (!m_inputComponentSlot)
        m_inputComponentSlot = makeUniquePtr<CInputComponent>(*m_systemManager->inputSystem());
    }

    const CTickComponent* tickComponent() const noexcept { return m_tickComponentSlot.get(); }
    const CTransformComponent* transformComponent() const noexcept { return m_transformComponentSlot.get(); }
    const CRenderComponent* renderComponent() const noexcept { return m_renderComponentSlot.get(); }
    const CCameraComponent* cameraComponent() const noexcept { return m_cameraComponentSlot.get(); }
    const CLightComponent* lightComponent() const noexcept { return m_lightComponentSlot.get(); }
    const CInputComponent* inputComponent() const noexcept { return m_inputComponentSlot.get(); }

    CTickComponent* tickComponent() noexcept { return m_tickComponentSlot.get(); }
    CTransformComponent* transformComponent() noexcept { return m_transformComponentSlot.get(); }
    CRenderComponent* renderComponent() noexcept { return m_renderComponentSlot.get(); }
    CCameraComponent* cameraComponent() noexcept { return m_cameraComponentSlot.get(); }
    CLightComponent* lightComponent() noexcept { return m_lightComponentSlot.get(); }
    CInputComponent* inputComponent() noexcept { return m_inputComponentSlot.get(); }

  private:
    FUniquePtr<CTickComponent> m_tickComponentSlot;
    FUniquePtr<CTransformComponent> m_transformComponentSlot;
    FUniquePtr<CRenderComponent> m_renderComponentSlot;
    FUniquePtr<CCameraComponent> m_cameraComponentSlot;
    FUniquePtr<CLightComponent> m_lightComponentSlot;
    FUniquePtr<CInputComponent> m_inputComponentSlot;

    sys::CSystemsManager* m_systemManager;
  };
}
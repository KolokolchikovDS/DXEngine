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
  export enum class EComponentType
  {
    Movement,
    Render,
    Light,
    Camera,
  };


  using ComponentVariant = std::variant<CMovementComponent, CRenderComponent, CCameraComponent, CLightComponent>;

  // TODO: Rework  THIS STUPID CLASS
  export class CComponentContainer
  {
  public:
    explicit CComponentContainer(sys::CSystemsManager* manager)
      : m_systemManager(manager)
    {
    }

    void createMovementComponent(
        core::CObjectId ownerId,
        const Vec3& pos   = Vec3::zero(),
        const Rot& rot    = Rot::zero(),
        const Vec3& scale = Vec3::one())
    {
      CMovementComponent comp{ownerId, m_systemManager->movementSystem(), pos, rot, scale};
      m_components.emplace(EComponentType::Movement, std::move(comp));
    }

    void createRenderComponent(
        core::CObjectId ownerId,
        const core::SMeshDrawingInfo& item,
        core::CInstanceId instanceId,
        bool m_isVisible             = true,
        core::EAlphaMode m_alphaMode = core::EAlphaMode::Opaque)
    {
      CRenderComponent ren{ownerId, m_systemManager->renderSystem(), item, instanceId, m_isVisible, m_alphaMode};
      m_components.emplace(EComponentType::Render, std::move(ren));
    }

    void createPerspectiveCameraComponent(core::CObjectId ownerId, const sys::SPerspectiveCameraInfo& info, bool isMainCamera = false)
    {
      CCameraComponent cam{ownerId, *m_systemManager->cameraSystem(), info, isMainCamera};
      m_components.emplace(EComponentType::Camera, std::move(cam));
    }

    void createOrthographicCameraComponent(core::CObjectId ownerId, const sys::SOrthographicCameraInfo& info, bool isMainCamera = false)
    {
      CCameraComponent cam{ownerId, *m_systemManager->cameraSystem(), info, isMainCamera};
      m_components.emplace(EComponentType::Camera, std::move(cam));
    }

    bool haveComponent(EComponentType type) const
    {
      return m_components.contains(type);
    }

    CMovementComponent* movementComponent()
    {
      if (m_components.contains(EComponentType::Movement))
        if (auto pComp = std::get_if<CMovementComponent>(&m_components.at(EComponentType::Movement)))
          return pComp;
      return nullptr;
    }

  private:
    FHashFlatMap<EComponentType, ComponentVariant> m_components;
    sys::CSystemsManager* m_systemManager;
  };
}
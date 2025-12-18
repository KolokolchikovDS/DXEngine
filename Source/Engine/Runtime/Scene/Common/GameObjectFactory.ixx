export module Engine.Runtime.Scene:GameObjectFactory;

import Engine.Runtime.GameObject;
import Engine.Runtime.Assets.MeshManager;
import Engine.Runtime.Systems.Export;

import Engine.Runtime.Input.Export;

import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;
import Engine.Foundation.CoreTypes;

import <functional>;


namespace scene
{
  export class CGameObjectFactory
  {
  public:
    explicit CGameObjectFactory(sys::CSystemsManager& manager)
      : m_systemManager{manager}
    {
    }

    CGameObjectFactory(const CGameObjectFactory&)            = delete;
    CGameObjectFactory& operator=(const CGameObjectFactory&) = delete;

    FUniquePtr<object::CGameObject> createEmptyObject() const { return makeUniquePtr<object::CGameObject>(&m_systemManager); }

    FUniquePtr<object::CGameObject> createRenderableGameObject(
        const Transform& transform,
        const asset::CMeshAsset* pMeshAsset) const
    {
      auto pObj = makeUniquePtr<object::CGameObject>(&m_systemManager);
      pObj->createMovementComponent(transform);
      pObj->createRenderComponent(pMeshAsset);

      //pObj->components().transformComponent()->addObjectVelocity(math::createRandomVec3(-200.0f, 200.0f)); // TODO: remove this test code
      pObj->components().transformComponent()->addObjectAngularVelocity(math::createRandomRotator(1.0f, 30.0f));
      // TODO: remove this test code
      return pObj;
    }

    FUniquePtr<object::CGameObject> createMainCamera(
        const Transform& transform,
        const sys::SPerspectiveCameraInfo& info = sys::SPerspectiveCameraInfo{})
    {
      auto pObj = makeUniquePtr<object::CGameObject>(&m_systemManager);

      pObj->createMovementComponent(transform);
      pObj->createPerspectiveCameraComponent(info, true);
      pObj->components().createInputComponent();

      if (auto pInputComp = pObj->components().inputComponent())
      {
        input::CKeyboardAction moveRight{"MoveRight", input::EKeyboardInputType::ButtonDown, 'D'};
        pInputComp->attachKeyboardAction("MoveRight", std::move(moveRight));

        input::CKeyboardAction moveLeft{"MoveLeft", input::EKeyboardInputType::ButtonDown, 'A'};
        pInputComp->attachKeyboardAction("MoveLeft", std::move(moveLeft));
      }

      auto tick = [pObject = pObj.get()](float dt) mutable
      {
        auto pTransformComp = pObject->components().transformComponent();
        if (!pTransformComp)
          return;

        if (auto pInputComp = pObject->components().inputComponent())
        {
          auto pRight = pInputComp->keyboardAction("MoveRight");
          auto pLeft  = pInputComp->keyboardAction("MoveLeft");
          if (!pRight || !pLeft)
            return;

          if (pRight->state() == input::EActionState::Triggered)
            pTransformComp->addObjectVelocity(pTransformComp->transform().rightVector() * 50000 * dt);
          else if (pLeft->state() == input::EActionState::Triggered)
            pTransformComp->addObjectVelocity(pTransformComp->transform().leftVector() * 50000 * dt);
          else
            pTransformComp->addObjectVelocity(Vec3{});
        }
      };


      pObj->createTickComponent(tick);


      return pObj;
    }

  private:
    sys::CSystemsManager& m_systemManager;
  };
}
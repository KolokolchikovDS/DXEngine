module;
#include <Core/KeyCode.h>
module Engine.Runtime.Gameplay.GameObjectFactory;
import Engine.Runtime.Input.Export;

import Engine.Foundation.CoreTypes;


FUniquePtr<gameplay::CGameObject> gameplay::CGameObjectFactory::createRenderableGameObject(
    const Transform& transform,
    const asset::CMeshAsset* pMeshAsset) const
{
  auto pObj = makeUniquePtr<gameplay::CGameObject>(&m_systemManager);
  pObj->components().createMovementComponent(transform);
  pObj->components().createRenderComponent(pMeshAsset);

  //pObj->components().transformComponent()->addObjectVelocity(math::createRandomVec3(-200.0f, 200.0f));
  pObj->components().transformComponent()->addAngularVelocity(math::createRandomRotator(1.0f, 30.0f));
  return pObj;
}

FUniquePtr<gameplay::CGameObject> gameplay::CGameObjectFactory::createMainCamera(
    const Transform& transform,
    const SPerspectiveCameraInfo& info)
 {
      auto pObj = makeUniquePtr<CGameObject>(&m_systemManager);

      pObj->components().createMovementComponent(transform);
      pObj->components().createPerspectiveCameraComponent(info, true);
      pObj->components().createInputComponent();

      if (auto pInputComp = pObj->components().inputComponent())
      {
        input::CKeyboardAction moveRight{"MoveRight", input::EKeyboardInputType::ButtonDown, 'D'};
        pInputComp->attachKeyboardAction("MoveRight", std::move(moveRight));

        input::CKeyboardAction moveLeft{"MoveLeft", input::EKeyboardInputType::ButtonDown, 'A'};
        pInputComp->attachKeyboardAction("MoveLeft", std::move(moveLeft));

        input::CKeyboardAction moveForward{"MoveForward", input::EKeyboardInputType::ButtonDown, 'W'};
        pInputComp->attachKeyboardAction("MoveForward", std::move(moveForward));

        input::CKeyboardAction moveBackward{"MoveBackward", input::EKeyboardInputType::ButtonDown, 'S'};
        pInputComp->attachKeyboardAction("MoveBackward", std::move(moveBackward));

        input::CKeyboardAction moveUp{"moveUp", input::EKeyboardInputType::ButtonDown, 'E'};
        pInputComp->attachKeyboardAction("moveUp", std::move(moveUp));

        input::CKeyboardAction moveDown{"moveDown", input::EKeyboardInputType::ButtonDown, 'Q'};
        pInputComp->attachKeyboardAction("moveDown", std::move(moveDown));

        input::CKeyboardAction acceleration{"Acceleration", input::EKeyboardInputType::ButtonDown, VK_SHIFT};
        pInputComp->attachKeyboardAction("Acceleration", std::move(acceleration));

        input::CMouseAction rotateCamera{"rotateCamera", input::EMouseInputType::RightButtonClick};
        pInputComp->attachMouseAction("rotateCamera", std::move(rotateCamera));
      }

      auto tick = [pObject = pObj.get()](float dt) mutable
      {
        auto pTransformComp = pObject->components().transformComponent();
        if (!pTransformComp)
          return;

        if (auto pInputComp = pObject->components().inputComponent())
        {
          auto pRight        = pInputComp->keyboardAction("MoveRight");
          auto pLeft         = pInputComp->keyboardAction("MoveLeft");
          auto pForward      = pInputComp->keyboardAction("MoveForward");
          auto pBackward     = pInputComp->keyboardAction("MoveBackward");
          auto pAcceleration = pInputComp->keyboardAction("Acceleration");
          auto pUp           = pInputComp->keyboardAction("moveUp");
          auto pDown         = pInputComp->keyboardAction("moveDown");
          if (!pRight || !pLeft || !pForward || !pBackward || !pAcceleration || !pUp || !pDown)
            return;

          float factor = 1.0f;
          if (pAcceleration->state() == input::EActionState::Triggered)
            factor = 10.0f;

          const auto transform = pTransformComp->transform();

          Vec3 velocity{};
          if (pRight->state() == input::EActionState::Triggered)
            velocity += transform.rightVector() * 1000 *  factor;
          if (pLeft->state() == input::EActionState::Triggered)
            velocity += transform.leftVector() * 1000 *  factor;

          if (pForward->state() == input::EActionState::Triggered)
            velocity += transform.forwardVector() * 1000 *  factor;
          if (pBackward->state() == input::EActionState::Triggered)
            velocity += transform.backwardVector() * 1000 *  factor;

          if (pUp->state() == input::EActionState::Triggered)
            velocity += Vec3{0.0f, 1.0f, 0.0f} * 1000 *  factor;
          if (pDown->state() == input::EActionState::Triggered)
            velocity += Vec3{0.0f, -1.0f, 0.0f} * 1000 *  factor;

          pTransformComp->addVelocity(velocity);


          const auto  sens = 12.0f;

          auto pRotate = pInputComp->mouseAction("rotateCamera");
          if (pRotate->state() == input::EActionState::Triggered)
          {
            const auto mouseDeltaVec = pRotate->mouseDelta();
            const auto pitchQuat     = math::createQuatFromAxisAngleDegrees(transform.rightVector(), mouseDeltaVec.y() * sens * dt);
            const auto yawQuat       = math::createQuatFromAxisAngleDegrees(Vec3::up(), mouseDeltaVec.x() * sens * dt);
            const auto rotationQuat = pitchQuat * yawQuat;
            pTransformComp->setRotation(transform.rotation() * rotationQuat);
          }

        }
      };
      
      pObj->components().createTickComponent(std::move(tick));
      return pObj;
    }
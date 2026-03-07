module;
#include <Core/KeyCode.h>
module Engine.Runtime.Gameplay.GameObjectFactory;


import Engine.Foundation.CoreTypes;


FUniquePtr<gameplay::CGameObject> gameplay::CGameObjectFactory::createRenderableGameObject(
    const Transform& transform,
    const asset::CMeshAsset* pMeshAsset) const
{
  auto pObj = makeUniquePtr<gameplay::CGameObject>(&m_systemManager);
  pObj->components().createMovementComponent(transform);
  pObj->components().createRenderComponent(pMeshAsset);

  //pObj->components().transformComponent()->addObjectVelocity(math::createRandomVec3(-200.0f, 200.0f));
  //pObj->components().transformComponent()->addAngularVelocity(math::createRandomRotator(1.0f, 30.0f));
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
  

      
      
      pObj->components().createTickComponent(std::move(tick));
      return pObj;
    }
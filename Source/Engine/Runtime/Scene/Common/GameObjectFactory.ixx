export module Engine.Runtime.Scene:GameObjectFactory;

import Engine.Runtime.GameObject;
import Engine.Runtime.Assets.MeshManager;
import Engine.Runtime.Systems.Export;

import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;
import Engine.Foundation.CoreTypes;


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

      pObj->components().transformComponent()->addObjectVelocity(math::createRandomVec3(-200.0f, 200.0f)); // TODO: remove this test code
      pObj->components().transformComponent()->addObjectAngularVelocity(math::createRandomRotator(1.0f, 30.0f)); // TODO: remove this test code
      return pObj;
    }

    FUniquePtr<object::CGameObject> createMainCamera(
        const Transform& transform,
        const sys::SPerspectiveCameraInfo& info = sys::SPerspectiveCameraInfo{}) const
    {
      auto pObj = makeUniquePtr<object::CGameObject>(&m_systemManager);
      
      pObj->createMovementComponent(transform);
      pObj->createPerspectiveCameraComponent(info, true);

      
      return pObj;
    }

  private:
    sys::CSystemsManager& m_systemManager;
  };
}
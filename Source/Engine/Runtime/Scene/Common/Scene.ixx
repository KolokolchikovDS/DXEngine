export module Engine.Runtime.Scene;
import :GameObjectFactory;

import Engine.Runtime.GameObject;
import Engine.Runtime.Systems.Manager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.ObjectId;

import <ranges>;


namespace scene
{
  export class CScene
  {
  public:
    CScene()
    {
      m_systemManager     = makeUniquePtr<sys::CSystemsManager>();
      m_gameObjectFactory = makeUniquePtr<CGameObjectFactory>(*m_systemManager);
    }

    void update(float dt) noexcept;

    bool contains(core::CObjectId id) const;
    size_t gameObjectsSize() const noexcept;
    object::CGameObject* gameObject(core::CObjectId id);

    core::SMeshRenderData renderData(core::CObjectId) const noexcept;
    FVector<core::SMeshRenderData> renderData(FVector<core::CObjectId>) const noexcept;
    auto renderDataView() const noexcept { return m_systemManager->renderSystem().renderDataView(); }

    core::CObjectId createGameObject();

    core::CObjectId createRenderableGameObject(
        const core::SRenderItem&,
        const Vec3& = Vec3::zero(),
        const Rot&  = Rot::zero(),
        const Vec3& = Vec3::one());

    core::CObjectId createMainCamera(
        const Vec3&                        = Vec3::zero(),
        const Rot&                         = Rot::zero(),
        const Vec3&                        = Vec3::one(),
        const sys::SPerspectiveCameraInfo& = sys::SPerspectiveCameraInfo{});

  private:
    FHashFlatMap<core::CObjectId, object::CGameObject> m_gameObjects;
    FUniquePtr<sys::CSystemsManager> m_systemManager;
    FUniquePtr<CGameObjectFactory> m_gameObjectFactory;
  };
}
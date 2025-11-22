export module Engine.Runtime.Scene;
import :GameObjectFactory;
import Engine.Runtime.GameObject;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.ObjectId;
import Engine.Runtime.Systems.Manager;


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

    void update(float dt) noexcept
    {
      m_systemManager->update(dt);
    }

    bool contains(core::CObjectId id) const
    {
      return m_gameObjects.contains(id);
    }

    object::CGameObject* gameObject(core::CObjectId id)
    {
      return &m_gameObjects.at(id);
    }

    core::CObjectId createGameObject();

    core::CObjectId createRenderableGameObject(
        core::CGpuMeshId,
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
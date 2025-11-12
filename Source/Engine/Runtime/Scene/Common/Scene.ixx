export module Engine.Runtime.Scene;
import :GameObjectFactory;
import Engine.Runtime.GameObject;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.EntityExport;
import Engine.Runtime.Systems.Manager;


namespace scene
{
  export class CGameObjectHandle;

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

    bool contains(EntityId id) const
    {
      return m_gameObjects.contains(id);
    }

    object::CGameObject* gameObject(EntityId id)
    {
      return &m_gameObjects.at(id);
    }

    CGameObjectHandle createGameObject();

    CGameObjectHandle createRenderableGameObject(
        const asset::CMeshHandle& mesh,
        const Vec3& pos   = Vec3::zero(),
        const Rot& rot    = Rot::zero(),
        const Vec3& scale = Vec3::one());

    CGameObjectHandle createMainCamera(
       const Vec3& pos                         = Vec3::zero(),
       const Rot& rot                          = Rot::zero(),
       const Vec3& scale                       = Vec3::one(),
       const sys::SPerspectiveCameraInfo& info = sys::SPerspectiveCameraInfo{});

  private:
    FHashFlatMap<EntityId, object::CGameObject> m_gameObjects;
    FUniquePtr<sys::CSystemsManager> m_systemManager;
    FUniquePtr<CGameObjectFactory> m_gameObjectFactory;
  };


  class CGameObjectHandle
  {
  public:
    explicit CGameObjectHandle(EntityId id, CScene* scene)
      : m_id(id),
        m_scene(scene)
    {
    }

    bool exists() const noexcept
    {
      return m_scene->contains(m_id);
    }

    object::CGameObject* get() const
    {
      return m_scene->gameObject(m_id);
    }

  private:
    EntityId m_id;
    CScene* m_scene;
  };
}
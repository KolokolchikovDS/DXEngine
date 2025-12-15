export module Engine.Runtime.Scene;
import :GameObjectFactory;

import Engine.Runtime.GameObject;
import Engine.Runtime.Systems.Manager;
import Engine.Runtime.Systems.Camera;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.ObjectId;
import Engine.Foundation.Logger;


namespace sys
{
  class CMeshBatch;
}

namespace scene
{
  export class CScene
  {
  public:
    explicit CScene(FUniquePtr<sys::CSystemsManager> systems)
      : m_systemManager{std::move(systems)}
    {
      m_gameObjectFactory = makeUniquePtr<CGameObjectFactory>(*m_systemManager);
    }

    CScene(const CScene&)            = delete;
    CScene& operator=(const CScene&) = delete;

    void update(float dt) noexcept;

    bool contains(core::CObjectId id) const;
    size_t gameObjectsNum() const noexcept;
    object::CGameObject* gameObject(core::CObjectId id);

    core::CObjectId createGameObject();
    core::CObjectId createRenderableGameObject(const Transform&, const asset::CMeshAsset*);
    core::CObjectId createMainCamera(const Transform&, const sys::SPerspectiveCameraInfo& = sys::SPerspectiveCameraInfo{});

    const FVector<core::SGpuInstanceData>& gpuInstanceData() const noexcept;
    const object::CGameObject* mainPerspectiveCamera() const noexcept;

    sys::CSystemsManager& systems() noexcept { return *m_systemManager; }
    const sys::CSystemsManager& systems() const noexcept { return *m_systemManager; }

  private:
    FHashFlatMap<core::CObjectId, FUniquePtr<object::CGameObject>> m_gameObjects;

    FUniquePtr<sys::CSystemsManager> m_systemManager; // TODO: replace unique on instance
    FUniquePtr<CGameObjectFactory> m_gameObjectFactory; // TODO: replace unique on instance
  };
}
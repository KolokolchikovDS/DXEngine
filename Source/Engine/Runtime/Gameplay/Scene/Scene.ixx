export module Engine.Runtime.Gameplay.Scene;
import :GameObjectFactory;

import Engine.Runtime.GameObject;
import Engine.Runtime.Systems.Manager;
import Engine.Runtime.Systems.Camera;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.ObjectId;
import Engine.Foundation.Logger;


namespace gameplay
{
  class CMeshBatch;
}

namespace gameplay
{
  export class CScene
  {
  public:
    explicit CScene(FUniquePtr<gameplay::CSystemsManager> systems)
      : m_systemManager{std::move(systems)}
    {
      m_gameObjectFactory = makeUniquePtr<CGameObjectFactory>(*m_systemManager);
    }

    CScene(const CScene&)            = delete;
    CScene& operator=(const CScene&) = delete;

    void update(float dt) noexcept;

    bool contains(core::CObjectId id) const;
    size_t gameObjectsNum() const noexcept;
    gameplay::CGameObject* gameObject(core::CObjectId id);

    core::CObjectId createGameObject();
    core::CObjectId createRenderableGameObject(const Transform&, const asset::CMeshAsset*);
    core::CObjectId createMainCamera(const Transform&, const gameplay::SPerspectiveCameraInfo& = gameplay::SPerspectiveCameraInfo{});

    const FVector<core::SGpuInstanceData>& gpuInstanceData() const noexcept;
    const gameplay::CGameObject* mainPerspectiveCamera() const noexcept;

    gameplay::CSystemsManager& systems() noexcept { return *m_systemManager; }
    const gameplay::CSystemsManager& systems() const noexcept { return *m_systemManager; }

  private:
    FUniquePtr<gameplay::CSystemsManager> m_systemManager; // TODO: replace unique on instance
    FHashFlatMap<core::CObjectId, FUniquePtr<gameplay::CGameObject>> m_gameObjects;
    FUniquePtr<CGameObjectFactory> m_gameObjectFactory; // TODO: replace unique on instance
  };
}
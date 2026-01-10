export module Engine.Runtime.Gameplay.Scene;

import Engine.Runtime.Gameplay.GameObjectFactory;
import Engine.Runtime.Gameplay.GameObject;
import Engine.Runtime.Gameplay.Systems.Export;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.ObjectId;
import Engine.Foundation.Logger;
import Engine.Foundation.Math;

import Engine.Runtime.Assets.MeshManager;

namespace gameplay
{
  class CMeshBatch;
}

namespace gameplay
{
  export class CScene
  {
  public:
    explicit CScene(FUniquePtr<CSystemsManager> systems)
      : m_systemManager{std::move(systems)}
    {
      m_gameObjectFactory = makeUniquePtr<CGameObjectFactory>(*m_systemManager);
    }

    CScene(const CScene&)            = delete;
    CScene& operator=(const CScene&) = delete;

    void update(float dt) noexcept;

    bool contains(core::CObjectId id) const;
    size_t gameObjectsCount() const noexcept;
    CGameObject* gameObject(core::CObjectId id);

    core::CObjectId createGameObject();
    core::CObjectId createRenderableGameObject(const Transform&, const asset::CMeshAsset*);
    core::CObjectId createMainCamera(const Transform&, const SPerspectiveCameraInfo& = SPerspectiveCameraInfo{});

    const FVector<core::SGpuInstanceData>& gpuInstanceData() const noexcept;
    const CGameObject* mainPerspectiveCamera() const noexcept;

    CSystemsManager& systems() noexcept { return *m_systemManager; }
    const CSystemsManager& systems() const noexcept { return *m_systemManager; }

  private:
    FUniquePtr<CSystemsManager> m_systemManager;
    FHashFlatMap<core::CObjectId, FUniquePtr<CGameObject>> m_gameObjects;
    FUniquePtr<CGameObjectFactory> m_gameObjectFactory;
  };
}
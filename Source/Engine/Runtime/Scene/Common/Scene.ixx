export module Engine.Runtime.Scene;
import :GameObjectFactory;

import Engine.Runtime.GameObject;
import Engine.Runtime.Systems.Manager;
import Engine.Runtime.Systems.Camera;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.ObjectId;
import Engine.Foundation.Logger;

import <ranges>;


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

    core::SMeshRenderData renderData(core::CObjectId) const noexcept;
    FVector<core::SMeshRenderData> renderData(FVector<core::CObjectId>) const noexcept;
    auto renderDataView() const noexcept { return m_systemManager->renderSystem()->renderDataView(); }

    core::CObjectId createGameObject();

    core::CObjectId createRenderableGameObject(
        const core::SMeshDrawingInfo&,
        const Vec3& = Vec3::zero(),
        const Rot&  = Rot::zero(),
        const Vec3& = Vec3::one());

    core::CObjectId createMainCamera(
        const Vec3&                        = Vec3::zero(),
        const Rot&                         = Rot::zero(),
        const Vec3&                        = Vec3::one(),
        const sys::SPerspectiveCameraInfo& = sys::SPerspectiveCameraInfo{});

    FVector<core::SCpuInstanceData> cpuInstanceData() const { return m_systemManager->transformSystem()->cpuInstanceData(); }
    FVector<core::SGpuInstanceData> gpuInstanceData() const { return m_systemManager->transformSystem()->gpuInstanceData(); }
    
    const object::CGameObject* mainPerspectiveCamera() const noexcept
    {
      const auto mainCameraId = m_systemManager->cameraSystem()->mainPerspectiveCameraId();
      if (m_gameObjects.contains(mainCameraId))
        return &m_gameObjects.at(mainCameraId);
      logError("CScene::mainPerspectiveCamera - Find camera object failed!");
      return nullptr;
    }

  private:
    FHashFlatMap<core::CObjectId, object::CGameObject> m_gameObjects;

    FUniquePtr<sys::CSystemsManager> m_systemManager; // TODO: replace unique on instance
    FUniquePtr<CGameObjectFactory> m_gameObjectFactory; // TODO: replace unique on instance
  };
}
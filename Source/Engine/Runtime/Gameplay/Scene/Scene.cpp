module Engine.Runtime.Gameplay.Scene;

import <utility>;


void gameplay::CScene::update(float dt) noexcept
{
  m_systemManager->update(dt);
}

size_t gameplay::CScene::gameObjectsCount() const noexcept
{
  return m_gameObjects.size();
}

bool gameplay::CScene::contains(core::CObjectId id) const
{
  return m_gameObjects.contains(id);
}

gameplay::CGameObject* gameplay::CScene::gameObject(core::CObjectId id)
{
  return m_gameObjects.at(id).get();
}

core::CObjectId gameplay::CScene::createGameObject()
{
  auto gameObject = m_gameObjectFactory->createEmptyObject();
  auto id         = gameObject->id();
  m_gameObjects.emplace(id, std::move(gameObject));
  return id;
}

core::CObjectId gameplay::CScene::createRenderableGameObject(
    const Transform& transform,
    const asset::CMeshAsset* pMeshAsset)
{
  auto gameObject = m_gameObjectFactory->createRenderableGameObject(transform, pMeshAsset);
  auto id         = gameObject->id();
  m_gameObjects.emplace(id, std::move(gameObject));
  return id;
}

core::CObjectId gameplay::CScene::createMainCamera(
    const Transform& transform,
    const gameplay::SPerspectiveCameraInfo& info)
{
  auto gameObject = m_gameObjectFactory->createMainCamera(transform, info);
  auto id         = gameObject->id();
  m_gameObjects.emplace(id, std::move(gameObject));
  return id;
}

const FVector<core::SGpuInstanceData>& gameplay::CScene::gpuInstanceData() const noexcept
{
  return m_systemManager->transformSystem().gpuInstanceData();
}

const gameplay::CGameObject* gameplay::CScene::mainPerspectiveCamera() const noexcept
{
  const auto mainCameraId = m_systemManager->cameraSystem().mainPerspectiveCameraId();
      
  if (m_gameObjects.contains(mainCameraId))
    return m_gameObjects.at(mainCameraId).get();
      
  logError("CScene::mainPerspectiveCamera - Find camera object failed!");
  return nullptr;
}
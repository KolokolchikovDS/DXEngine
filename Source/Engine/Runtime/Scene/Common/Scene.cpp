module Engine.Runtime.Scene;

import <utility>;


void scene::CScene::update(float dt) noexcept
{
  m_systemManager->update(dt);
}

size_t scene::CScene::gameObjectsNum() const noexcept
{
  return m_gameObjects.size();
}

bool scene::CScene::contains(core::CObjectId id) const
{
  return m_gameObjects.contains(id);
}

object::CGameObject* scene::CScene::gameObject(core::CObjectId id)
{
  return m_gameObjects.at(id).get();
}

core::CObjectId scene::CScene::createGameObject()
{
  auto gameObject = m_gameObjectFactory->createEmptyObject();
  auto id         = gameObject->id();
  m_gameObjects.emplace(id, std::move(gameObject));
  return id;
}

core::CObjectId scene::CScene::createRenderableGameObject(
    const Transform& transform,
    const asset::CMeshAsset* pMeshAsset)
{
  auto gameObject = m_gameObjectFactory->createRenderableGameObject(transform, pMeshAsset);
  auto id         = gameObject->id();
  m_gameObjects.emplace(id, std::move(gameObject));
  return id;
}

core::CObjectId scene::CScene::createMainCamera(
    const Transform& transform,
    const sys::SPerspectiveCameraInfo& info)
{
  auto gameObject = m_gameObjectFactory->createMainCamera(transform, info);
  auto id         = gameObject->id();
  m_gameObjects.emplace(id, std::move(gameObject));
  return id;
}

const FVector<core::SGpuInstanceData>& scene::CScene::gpuInstanceData() const noexcept
{
  return m_systemManager->transformSystem()->gpuInstanceData();
}

const object::CGameObject* scene::CScene::mainPerspectiveCamera() const noexcept
{
  const auto mainCameraId = m_systemManager->cameraSystem()->mainPerspectiveCameraId();
      
  if (m_gameObjects.contains(mainCameraId))
    return m_gameObjects.at(mainCameraId).get();
      
  logError("CScene::mainPerspectiveCamera - Find camera object failed!");
  return nullptr;
}
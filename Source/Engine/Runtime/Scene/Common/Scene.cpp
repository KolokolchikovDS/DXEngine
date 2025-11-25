module Engine.Runtime.Scene;

import <utility>;


core::CObjectId scene::CScene::createGameObject()
{
  auto gameObject = m_gameObjectFactory->createEmptyObject();
  auto id = gameObject.id();
  m_gameObjects.emplace(id, std::move(gameObject));
  return id;
}

core::CObjectId scene::CScene::createRenderableGameObject(
    const core::SMeshDrawingInfo& info,
    const Vec3& pos,
    const Rot& rot,
    const Vec3& scale)
{
  auto gameObject = m_gameObjectFactory->createRenderableGameObject(info, pos, rot, scale);
  auto id = gameObject.id();
  m_gameObjects.emplace(id, std::move(gameObject));
  return id;
}

core::CObjectId scene::CScene::createMainCamera(
    const Vec3& pos,
    const Rot& rot,
    const Vec3& scale,
    const sys::SPerspectiveCameraInfo& info)
{
  auto gameObject = m_gameObjectFactory->createMainCamera(pos, rot, scale, info);
  auto id = gameObject.id();
  m_gameObjects.emplace(id, std::move(gameObject));
  return id;
}
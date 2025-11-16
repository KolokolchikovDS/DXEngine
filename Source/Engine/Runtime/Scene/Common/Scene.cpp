module Engine.Runtime.Scene;
import <utility>;


scene::CGameObjectHandle scene::CScene::createGameObject()
{
  auto gameObject = m_gameObjectFactory->createEmptyObject();
  auto id = gameObject.id();
  m_gameObjects.emplace(id, std::move(gameObject));
  return CGameObjectHandle{id, this};
}

scene::CGameObjectHandle scene::CScene::createRenderableGameObject(
    const asset::CMeshHandle& mesh,
    const Vec3& pos,
    const Rot& rot,
    const Vec3& scale)
{
  auto gameObject = m_gameObjectFactory->createRenderableGameObject(mesh, pos, rot, scale);
  auto id = gameObject.id();
  m_gameObjects.emplace(id, std::move(gameObject));
  return CGameObjectHandle{id, this};
}

scene::CGameObjectHandle scene::CScene::createMainCamera(
    const Vec3& pos,
    const Rot& rot,
    const Vec3& scale,
    const sys::SPerspectiveCameraInfo& info)
{
  auto gameObject = m_gameObjectFactory->createMainCamera(pos, rot, scale, info);
  auto id = gameObject.id();
  m_gameObjects.emplace(id, std::move(gameObject));
  return CGameObjectHandle{id, this};
}
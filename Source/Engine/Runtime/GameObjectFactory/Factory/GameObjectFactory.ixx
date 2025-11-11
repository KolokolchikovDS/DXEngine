export module Engine.Runtime.GameObjectFactory;
import Engine.Runtime.GameObject;
import Engine.Runtime.Assets.MeshManager;
import Engine.Foundation.Math;

export namespace scene
{
  // object::CGameObject createEmptyObject()
  // {
  //   return object::CGameObject{};
  // }
  //
  // object::CGameObject createMesh(
  //     const asset::CMeshHandle& mesh,
  //     const Vec3& pos   = Vec3::zero(),
  //     const Rot& rot    = Rot::zero(),
  //     const Vec3& scale = Vec3::one())
  // {
  //   object::CGameObject obj{};
  //   obj.createTransformComponent(pos, rot, scale);
  //   obj.createRenderComponent(mesh);
  //   return obj;
  // }
  //
  // object::CGameObject createCamera(
  //     const Vec3& pos   = Vec3::zero(),
  //     const Rot& rot    = Rot::zero(),
  //     const Vec3& scale = Vec3::one())
  // {
  //   object::CGameObject obj{};
  //   obj.createTransformComponent(pos, rot, scale);
  //   obj.attachCameraComponent();
  //   return obj;
  // }
}
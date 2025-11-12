export module Engine.Runtime.Scene:GameObjectFactory;
import Engine.Runtime.GameObject;
import Engine.Runtime.Assets.MeshManager;
import Engine.Runtime.Systems.Manager;
import Engine.Foundation.Math;
import Engine.Runtime.Systems.Export;


namespace scene
{
  export class CGameObjectFactory
  {
  public:
    explicit CGameObjectFactory(sys::CSystemsManager& manager)
      : m_systemManager{manager}
    {
    }

    object::CGameObject createEmptyObject() 
    {
      return object::CGameObject{m_systemManager};
    }

    object::CGameObject createRenderableGameObject(
        const asset::CMeshHandle& mesh,
        const Vec3& pos   = Vec3::zero(),
        const Rot& rot    = Rot::zero(),
        const Vec3& scale = Vec3::one()) 
    {
      object::CGameObject obj{m_systemManager};
      obj.createMovementComponent(pos, rot, scale);
      obj.createRenderComponent(mesh);
      return obj;
    }

    object::CGameObject createMainCamera(
        const Vec3& pos                         = Vec3::zero(),
        const Rot& rot                          = Rot::zero(),
        const Vec3& scale                       = Vec3::one(),
        const sys::SPerspectiveCameraInfo& info = sys::SPerspectiveCameraInfo{}) 
    {
      object::CGameObject obj{m_systemManager};
      obj.createMovementComponent(pos, rot, scale);
      obj.createPerspectiveCameraComponent(info, true);
      return obj;
    }

  private:
    sys::CSystemsManager& m_systemManager;
  };
}
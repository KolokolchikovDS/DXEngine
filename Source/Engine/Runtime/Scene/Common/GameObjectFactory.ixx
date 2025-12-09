export module Engine.Runtime.Scene:GameObjectFactory;

import Engine.Runtime.GameObject;
import Engine.Runtime.Assets.MeshManager;
import Engine.Runtime.Systems.Export;

import Engine.Foundation.Math;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;


namespace scene
{
  export class CGameObjectFactory
  {
  public:
    explicit CGameObjectFactory(sys::CSystemsManager& manager) : m_systemManager{manager} {}

    CGameObjectFactory(const CGameObjectFactory&)            = delete;
    CGameObjectFactory& operator=(const CGameObjectFactory&) = delete;

    object::CGameObject createEmptyObject() const { return object::CGameObject{&m_systemManager}; }

    object::CGameObject createRenderableGameObject(
        const core::SMeshDrawingInfo& item,
        const Vec3& pos   = Vec3::zero(),
        const Rot& rot    = Rot::zero(),
        const Vec3& scale = Vec3::one()) const
    {
      object::CGameObject obj{&m_systemManager};
      obj.createMovementComponent(pos, rot, scale);
      obj.createRenderComponent(item);
      return obj;
    }

    object::CGameObject createMainCamera(
        const Vec3& pos                         = Vec3::zero(),
        const Rot& rot                          = Rot::zero(),
        const Vec3& scale                       = Vec3::one(),
        const sys::SPerspectiveCameraInfo& info = sys::SPerspectiveCameraInfo{}) const
    {
      object::CGameObject obj{&m_systemManager};
      obj.createMovementComponent(pos, rot, scale);
      obj.createPerspectiveCameraComponent(info, true);
      return obj;
    }

  private:
    sys::CSystemsManager& m_systemManager;
  };
}
export module Engine.Runtime.GameObject.CameraComponent;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.Math;
import Engine.Runtime.Systems.Camera;
import Engine.Foundation.EntityExport;


namespace object
{
  export class CCameraComponent
  {
  public:
    explicit CCameraComponent(EntityId ownerId, const sys::SPerspectiveCameraInfo& info)
    {
      
    }

    explicit CCameraComponent(EntityId ownerId, const sys::SOrthographicCameraInfo& info)
    {
      
    }


  private:
    EntityId m_ownerId;
    sys::CCameraSystem* m_system;
  };

  
}
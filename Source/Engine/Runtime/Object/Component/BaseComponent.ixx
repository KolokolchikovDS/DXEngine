export module Engine.Runtime.GameObject.BaseComponent;
import Engine.Foundation.CoreTypes;

namespace object
{
  export enum class EComponentType
  {
    Mesh,
    Camera,
    Light,
    Transform,
    
  };

  
  export class CBaseComponent
  {
  public:
    explicit CBaseComponent() noexcept               = default;
    virtual ~CBaseComponent()                        = default;
    CBaseComponent(const CBaseComponent&)            = delete;
    CBaseComponent& operator=(const CBaseComponent&) = delete;
  };
}
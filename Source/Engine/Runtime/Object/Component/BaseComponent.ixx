export module Engine.Runtime.GameObject.BaseComponent;
import Engine.Foundation.CoreTypes;

namespace obj
{
  export enum class EComponentType
  {
    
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
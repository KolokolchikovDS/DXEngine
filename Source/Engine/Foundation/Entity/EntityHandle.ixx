export module Engine.Foundation.EntityHandle;
import Engine.Foundation.Entity;

namespace core
{

  export class IEntityHandle
  {
  public:
    virtual ~IEntityHandle() = default;
    virtual EntityId id() const = 0;
    virtual bool exist() const = 0;
    virtual const CEntity* entity() const = 0;
    virtual EEntityType type() const = 0;
  };
}
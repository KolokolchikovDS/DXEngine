export module Engine.Foundation.Entity;
import Engine.Foundation.EntityId;


namespace core
{
  export class CEntity
  {
    public:
    virtual ~CEntity() = default;
    explicit CEntity(EntityId id) : m_id(id) {}

    EntityId id() const noexcept { return m_id; }
    
  private:
    EntityId m_id;
  };
}
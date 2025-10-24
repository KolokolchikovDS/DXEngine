export module Engine.Foundation.Entity;
import Engine.Foundation.EntityId;


namespace core
{
  export class CEntity
  {
  public:
    explicit CEntity(EntityId id)
      : m_id(id)
    {
    }

    CEntity(const CEntity&)            = delete;
    CEntity& operator=(const CEntity&) = delete;
    CEntity(CEntity&&)                 = default;
    CEntity& operator=(CEntity&&)      = default;
    virtual ~CEntity()                 = default;

    EntityId id() const noexcept { return m_id; }

  private:
    EntityId m_id;
  };
}
export module Engine.Foundation.Entity;
export import :EntityId;
export import :Type;


namespace core
{
  export class CEntity
  {
  public:
    explicit CEntity(EntityId id)
      : m_id(id)
    {
    }

    virtual ~CEntity() = default;

    EntityId id() const noexcept { return m_id; }

  private:
    EntityId m_id;
  };
}
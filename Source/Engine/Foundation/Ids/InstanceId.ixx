export module Engine.Foundation.InstanceId;
import Engine.Foundation.CoreTypes;

export import <compare>;

namespace core
{
  export class CInstanceId
  {
  public:
    CInstanceId() = default;

    explicit CInstanceId(int32 id)
      : m_id{id}
    {
    }

    auto operator<=>(const CInstanceId&) const = default;

    CInstanceId operator++(int)
    {
      CInstanceId res{m_id};
      ++m_id;
      return res;
    }

    explicit operator int() const
    {
      return m_id;
    }

    static CInstanceId invalidId() { return CInstanceId{}; }

  private:
    int32 m_id = -1;
  };
}
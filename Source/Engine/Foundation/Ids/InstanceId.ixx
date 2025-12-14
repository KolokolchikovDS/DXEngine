module;
#include <boost/container_hash/hash.hpp>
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

    explicit operator size_t() const
    {
      if (m_id >= 0)
        return static_cast<size_t>(m_id);
      return 0;
    }

    static CInstanceId invalid() { return CInstanceId{}; }

    bool isValid() const { return m_id >= 0; }

  private:
    int32 m_id = -1;
  };
  
  export std::size_t hash_value(const CInstanceId& k)
  {
    boost::hash<size_t> hasher;
    return hasher(static_cast<size_t>(k));
  }
}
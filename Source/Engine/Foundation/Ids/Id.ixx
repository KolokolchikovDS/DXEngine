module;
#include <boost/container_hash/hash.hpp>
export module Engine.Foundation.Id;

import Engine.Foundation.CoreTypes;
export import Engine.Foundation.IdConstants;
import Engine.Foundation.SequenceIdGenerator;
export import <compare>;


namespace core
{
  export template <typename TTag, IdType StartId>
  class CId
  {
  public:
    explicit CId()
      : m_id{generator().nextId()}
    {
    }

    auto operator<=>(const CId&) const = default;

    explicit operator IdType() const { return m_id; }
    static CId invalid() { return CId{c_invalidId}; }

  private:
    explicit CId(IdType id)
      : m_id{id}
    {
    }

    static CSequenceIdGenerator& generator()
    {
      static CSequenceIdGenerator g_generator{StartId};
      return g_generator;
    }

    IdType m_id;
  };

  export template <typename TTag, IdType StartId>
  std::size_t hash_value(const CId<TTag, StartId>& key)
  {
    boost::hash<IdType> hasher;
    return hasher(static_cast<IdType>(key));
  }
}
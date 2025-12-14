module;
#include <boost/container_hash/hash.hpp>
export module Engine.Foundation.ObjectId;
import Engine.Foundation.CoreTypes;
export import Engine.Foundation.IdConstants;
export import Engine.Foundation.SequenceIdGenerator;
export import <compare>;


namespace core
{
  CSequenceIdGenerator g_objectIdGenerator{c_startObjectIdGeneration};
  
  export class CObjectId
  {
  public:
    explicit CObjectId()
      : m_id{g_objectIdGenerator.nextId()}
    {}

    
    auto operator<=>(const CObjectId&) const = default;
    explicit operator IdType() const { return m_id; }
    static CObjectId invalid() { return CObjectId{c_invalidId}; }

  private:
    explicit CObjectId(IdType id)
       : m_id{id}
    {}
    
    IdType m_id;
  };

  export std::size_t hash_value(const CObjectId& k)
  {
    boost::hash<IdType> hasher;
    return hasher(static_cast<IdType>(k));
  }
}
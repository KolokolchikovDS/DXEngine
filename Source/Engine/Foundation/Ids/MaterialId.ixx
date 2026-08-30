module;
#include <boost/container_hash/hash.hpp>
export module Engine.Foundation.MaterialId;
import Engine.Foundation.CoreTypes;
export import Engine.Foundation.IdConstants;
import Engine.Foundation.SequenceIdGenerator;


namespace core
{
  CSequenceIdGenerator g_materialIdGenerator{c_startMaterialIdGeneration};
  
  export class CMaterialId
  {
  public:
    explicit CMaterialId()
      : m_id{g_materialIdGenerator.nextId()}
    {}

    bool operator==(const CMaterialId&) const = default;
    explicit operator IdType() const { return m_id; }
    static CMaterialId invalid() { return CMaterialId{c_invalidId}; }

  private:
    explicit CMaterialId(IdType id)
       : m_id{id}
    {}
    
    IdType m_id;
  };

  export std::size_t hash_value(const CMaterialId& key)
  {
    boost::hash<IdType> hasher;
    return hasher(static_cast<IdType>(key));
  }
}
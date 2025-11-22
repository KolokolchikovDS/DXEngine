module;
#include <boost/container_hash/hash.hpp>
export module Engine.Foundation.MeshId;
import Engine.Foundation.CoreTypes;
export import Engine.Foundation.IdConstants;
import Engine.Foundation.SequenceIdGenerator;
export import <compare>;

namespace core
{
  CSequenceIdGenerator g_meshIdGenerator{c_startMeshIdGeneration};
  
  export class CMeshId
  {
  public:
    explicit CMeshId()
      : m_id{g_meshIdGenerator.nextId()}
    {}

    auto operator<=>(const CMeshId&) const = default;
    explicit operator IdType() const { return m_id; }
    static CMeshId invalid() { return CMeshId{c_invalidId}; }

  private:
    explicit CMeshId(IdType id)
       : m_id{id}
    {}
    
    IdType m_id;
  };

  export std::size_t hash_value(const CMeshId& k)
  {
    boost::hash<IdType> hasher;
    return hasher(static_cast<IdType>(k));
  }
}
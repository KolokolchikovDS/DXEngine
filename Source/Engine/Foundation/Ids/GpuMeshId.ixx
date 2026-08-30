module;
#include <boost/container_hash/hash.hpp>
export module Engine.Foundation.GpuMeshId;
import Engine.Foundation.CoreTypes;
export import Engine.Foundation.IdConstants;
import Engine.Foundation.SequenceIdGenerator;

export import <compare>;

namespace core
{
  CSequenceIdGenerator g_meshIdGenerator{c_startGpuMeshIdGeneration};
  
  export class CGpuMeshId
  {
  public:
    explicit CGpuMeshId()
      : m_id{g_meshIdGenerator.nextId()}
    {}

    auto operator<=>(const CGpuMeshId&) const = default;

    explicit operator IdType() const { return m_id; }
    static CGpuMeshId invalid() { return CGpuMeshId{c_invalidId}; }

  private:
    explicit CGpuMeshId(IdType id)
       : m_id{id}
    {}
    
    IdType m_id;
  };

  export std::size_t hash_value(const CGpuMeshId& key)
  {
    boost::hash<IdType> hasher;
    return hasher(static_cast<IdType>(key));
  }
}
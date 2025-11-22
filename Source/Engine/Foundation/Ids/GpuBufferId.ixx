module;
#include <boost/container_hash/hash.hpp>
export module Engine.Foundation.GpuBufferId;
import Engine.Foundation.CoreTypes;
export import Engine.Foundation.IdConstants;
import Engine.Foundation.SequenceIdGenerator;
export import <compare>;

namespace core
{
  CSequenceIdGenerator g_gpuBufferIdGenerator{c_startGpuBufferIdGeneration};
  
  export class CGpuBufferId
  {
  public:
    explicit CGpuBufferId()
      : m_id{g_gpuBufferIdGenerator.nextId()}
    {}

    auto operator<=>(const CGpuBufferId&) const = default;
    explicit operator IdType() const { return m_id; }
    static CGpuBufferId invalid() { return CGpuBufferId{c_invalidId}; }

  private:
    explicit CGpuBufferId(IdType id)
       : m_id{id}
    {}
    
    IdType m_id;
  };

  export std::size_t hash_value(const CGpuBufferId& k)
  {
    boost::hash<IdType> hasher;
    return hasher(static_cast<IdType>(k));
  }
}
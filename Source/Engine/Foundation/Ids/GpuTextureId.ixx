module;
#include <boost/container_hash/hash.hpp>
export module Engine.Foundation.GpuTextureId;
import Engine.Foundation.CoreTypes;
export import Engine.Foundation.IdConstants;
import Engine.Foundation.SequenceIdGenerator;

export import <compare>;

namespace core
{
  CSequenceIdGenerator g_textureIdGenerator{c_startGpuTextureIdGeneration};
  
  export class CGpuTextureId
  {
  public:
    explicit CGpuTextureId()
      : m_id{g_textureIdGenerator.nextId()}
    {}

    auto operator<=>(const CGpuTextureId&) const = default;

    explicit operator IdType() const { return m_id; }
    static CGpuTextureId invalid() { return CGpuTextureId{c_invalidId}; }

  private:
    explicit CGpuTextureId(IdType id)
       : m_id{id}
    {}
    
    IdType m_id;
  };

  export std::size_t hash_value(const CGpuTextureId& key)
  {
    boost::hash<IdType> hasher;
    return hasher(static_cast<IdType>(key));
  }
}
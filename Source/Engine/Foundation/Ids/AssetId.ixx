module;
#include <boost/container_hash/hash.hpp>
export module Engine.Foundation.AssetId;
import Engine.Foundation.CoreTypes;
export  import Engine.Foundation.IdConstants;
import Engine.Foundation.SequenceIdGenerator;
export import <compare>;

namespace core
{
  CSequenceIdGenerator g_assetIdGenerator{c_startAssetIdGeneration};

  export class CAssetId
  {
  public:
    explicit CAssetId()
      : m_id{g_assetIdGenerator.nextId()}
    {
    }

    auto operator<=>(const CAssetId&) const = default;
    explicit operator IdType() const { return m_id; }
    static CAssetId invalid() { return CAssetId{c_invalidId}; }

  private:
    explicit CAssetId(IdType id)
      : m_id{id}
    {
    }

    IdType m_id;
  };

  export std::size_t hash_value(const CAssetId& k)
  {
    boost::hash<IdType> hasher;
    return hasher(static_cast<IdType>(k));
  }
}


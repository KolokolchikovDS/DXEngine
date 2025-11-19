export module Engine.Foundation.AssetId;
import Engine.Foundation.CoreTypes;
export  import Engine.Foundation.IdConstants;
import Engine.Foundation.SequenceIdGenerator;
import <compare>;

namespace core
{
  CSequenceIdGenerator g_assetIdGenerator{c_startAssetIdGeneration};
  
  export class CAssetId
  {
  public:
    explicit CAssetId()
      : m_id{g_assetIdGenerator.nextId()}
    {}

    auto operator<=>(const CAssetId&) const = default;
    operator IdType() const { return m_id; }
    static CAssetId invalid() { return CAssetId{c_invalidId}; }

  private:
    explicit CAssetId(IdType id)
       : m_id{id}
    {}
    
    IdType m_id;
  };
}
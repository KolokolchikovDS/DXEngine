export module Engine.Foundation.MaterialId;
import Engine.Foundation.CoreTypes;
export import Engine.Foundation.IdConstants;
import Engine.Foundation.SequenceIdGenerator;
import <compare>;


namespace core
{
  CSequenceIdGenerator g_materialIdGenerator{c_startMaterialIdGeneration};
  
  export class CMaterialId
  {
  public:
    explicit CMaterialId()
      : m_id{g_materialIdGenerator.nextId()}
    {}

    auto operator<=>(const CMaterialId&) const = default;
    operator IdType() const { return m_id; }
    static CMaterialId invalid() { return CMaterialId{c_invalidId}; }

  private:
    explicit CMaterialId(IdType id)
       : m_id{id}
    {}
    
    IdType m_id;
  };
}
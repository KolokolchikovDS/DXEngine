export module Engine.Foundation.ObjectId;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.IdConstants;
import Engine.Foundation.SequenceIdGenerator;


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
    
    static CObjectId invalid() { return CObjectId{c_invalidId}; }

  private:
    explicit CObjectId(IdType id)
       : m_id{id}
    {}
    
    IdType m_id;
  };
}
export module Engine.Foundation.MeshId;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.IdConstants;
import Engine.Foundation.SequenceIdGenerator;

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
    
    static CMeshId invalid() { return CMeshId{c_invalidId}; }

  private:
    explicit CMeshId(IdType id)
       : m_id{id}
    {}
    
    IdType m_id;
  };
}
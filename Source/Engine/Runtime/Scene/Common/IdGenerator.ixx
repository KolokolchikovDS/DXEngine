export module Engine.Runtime.IdGenerator;
import Engine.Foundation.CoreTypes;


namespace scene
{
  export using NodeId = uint32;

  export constexpr NodeId c_undefinedId = 0u;
  export constexpr NodeId c_rootId = 1u;
  
  export class CIdGenerator
  {
  public:
    CIdGenerator() = default;

    NodeId nextId() noexcept { return m_currentId++; }

  private:
    NodeId m_currentId = 2u;
  };
}
export module Engine.Runtime.SceneNodeFactory:IdGenerator;
import Engine.Foundation.CoreTypes;


namespace scene
{
  export using NodeId = uint32;

  
  class CIdGenerator
  {
  public:
    CIdGenerator() = default;

    NodeId nextId() noexcept { return m_currentId++; }

  private:
    NodeId m_currentId = 0u;
  };
}
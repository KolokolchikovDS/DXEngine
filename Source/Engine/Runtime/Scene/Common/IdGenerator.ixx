export module Engine.Runtime.Scene:IdGenerator;
import Engine.Foundation.CoreTypes;


namespace scene
{
  export class CIdGenerator
  {
  public:
    CIdGenerator() = default;

    NodeId nextId() noexcept { return m_currentId++; }

  private:
    NodeId m_currentId = 100;
  };
}
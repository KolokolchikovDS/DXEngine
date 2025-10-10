export module Engine.Runtime.SceneNodeFactory;
import Engine.Runtime.IdGenerator;

namespace scene
{
  class CSceneNodeFactory
  {
  public:
    CSceneNodeFactory() = default;

  private:
    CIdGenerator m_idGenerator;
  };
}
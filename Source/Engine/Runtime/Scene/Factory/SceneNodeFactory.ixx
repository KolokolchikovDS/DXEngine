export module Engine.Runtime.SceneNodeFactory;
import :IdGenerator;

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
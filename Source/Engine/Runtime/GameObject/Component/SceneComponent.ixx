export module Engine.Runtime.GameObject.SceneComponent;
import Engine.Runtime.Scene.Export;


namespace object
{
  class CSceneComponent
  {
  public:
    explicit CSceneComponent(const scene::CSceneNodeHandle& handle)
      : m_nodeHandle{handle}
    {
    }

    

  private:
    scene::CSceneNodeHandle m_nodeHandle;
  };
}
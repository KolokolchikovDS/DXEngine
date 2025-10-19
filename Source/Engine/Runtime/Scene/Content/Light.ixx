export module Engine.Runtime.Scene.Content:Light;
import Engine.Runtime.Scene.Node;

namespace scene
{
  export class CLight : public CSceneLeaf
  {
  public:
    explicit CLight(const FString& name)
      : CSceneLeaf{name, ESceneContentFlag::Light}
    {
      
    }
  };
}
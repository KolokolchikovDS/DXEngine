export module Engine.Runtime.Scene.Node:Leaf;
import Engine.Foundation.CoreTypes;

namespace scene
{
  export enum class ESceneContentFlag
  {
    None,
    Mesh,
    Light,
    Camera,
  };
  
  export class CSceneLeaf
  {
  public:
    explicit CSceneLeaf(const FString& name, ESceneContentFlag flag = ESceneContentFlag::None) noexcept
      : m_name{name},
        m_contentFlag(flag)
    {
    }

    virtual ~CSceneLeaf()                    = default;
    CSceneLeaf(const CSceneLeaf&)            = delete;
    CSceneLeaf(CSceneLeaf&&)                 = delete;
    CSceneLeaf& operator=(const CSceneLeaf&) = delete;
    CSceneLeaf& operator=(CSceneLeaf&&)      = delete;
    
    ESceneContentFlag contentFlag() const noexcept { return m_contentFlag; }
    const FString& name() const noexcept { return m_name; }

  private:
    FString m_name;
    ESceneContentFlag m_contentFlag;
  };
}
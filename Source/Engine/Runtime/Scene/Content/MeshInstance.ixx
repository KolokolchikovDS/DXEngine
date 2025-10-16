export module Engine.Runtime.Scene.Content:MeshInstance;
import Engine.Runtime.Scene.Node;
import Engine.Foundation.CoreTypes;

namespace scene
{
  export enum class EAlphaMode : uint8
  {
    Opaque,
    AlphaTested,
    Transparent
  };

  export struct SMeshInfo
  {
    uint32 meshId        = 0;
    uint32 materialId    = 0;
    bool isVisible       = true;
    EAlphaMode alphaMode = EAlphaMode::Opaque;
  };

  export class CStaticMeshInstance : public CSceneLeaf
  {
  public:
    explicit CStaticMeshInstance(const SMeshInfo& info, const FString& name)
      : CSceneLeaf{name, ESceneContentFlag::Mesh},
        m_meshInfo(info)
    {
    }
    ~CStaticMeshInstance() override = default;
    
    const SMeshInfo& meshInfo() const noexcept { return m_meshInfo; }

  private:
    SMeshInfo m_meshInfo;
  };
  
}
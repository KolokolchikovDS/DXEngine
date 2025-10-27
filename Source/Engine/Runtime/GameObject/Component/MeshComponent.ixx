export module Engine.Runtime.GameObject.MeshComponent;
import Engine.Runtime.GameObject.BaseComponent;
import Engine.Runtime.Scene.Node;
import Engine.Foundation.CoreTypes;

namespace gameObj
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

  export class CMeshComponent : public CBaseComponent
  {
  public:
    explicit CMeshComponent(const SMeshInfo& info, const FString& name)
      : m_meshInfo(info)
    {
    }

    ~CMeshComponent() override = default;

    const SMeshInfo& meshInfo() const noexcept { return m_meshInfo; }

  private:
    SMeshInfo m_meshInfo;
  };
}
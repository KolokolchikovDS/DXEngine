export module Engine.Runtime.GameObject.MeshComponent;
import :Info;
import Engine.Runtime.GameObject.BaseComponent;
import Engine.Runtime.Scene.Node;
import Engine.Foundation.CoreTypes;

namespace gameObj
{
  export class CMeshComponent : public CBaseComponent
  {
  public:
    explicit CMeshComponent(const SMeshInfo& info)
      : m_meshInfo(info)
    {
    }

    ~CMeshComponent() override = default;

    const SMeshInfo& meshInfo() const noexcept { return m_meshInfo; }

  private:
    SMeshInfo m_meshInfo;
  };
}
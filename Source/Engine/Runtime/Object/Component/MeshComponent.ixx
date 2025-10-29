export module Engine.Runtime.GameObject.MeshComponent;
import :Info;
import Engine.Runtime.GameObject.BaseComponent;
import Engine.Runtime.Scene.Node;
import Engine.Foundation.CoreTypes;

namespace object
{
  export class CPrimitiveComponent : public CBaseComponent
  {
  public:
    explicit CPrimitiveComponent(const SMeshInfo& info)
      : m_meshInfo(info)
    {
    }

    ~CPrimitiveComponent() override = default;

    const SMeshInfo& meshInfo() const noexcept { return m_meshInfo; }

  private:
    SMeshInfo m_meshInfo;
  };
}
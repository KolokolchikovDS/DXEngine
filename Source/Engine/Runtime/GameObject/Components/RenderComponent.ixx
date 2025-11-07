export module Engine.Runtime.GameObject.RenderComponent;
import Engine.Foundation.EntityExport;
import Engine.Runtime.Assets.MeshManager;
import Engine.Foundation.CoreTypes;
import <utility>;

namespace object
{
  export enum class EAlphaMode : uint8
  {
    Opaque,
    AlphaTested,
    Transparent
  };


  export class CRenderComponent
  {
  public:
    explicit CRenderComponent(EntityId id, asset::CMeshHandle mesh)
      : m_ownerId{id},
        m_mesh(std::move(mesh))
    {
    }

    CRenderComponent(const CRenderComponent&)            = delete;
    CRenderComponent& operator=(const CRenderComponent&) = delete;
    CRenderComponent(CRenderComponent&&)                 = default;

    CRenderComponent& operator=(CRenderComponent&& rhs) noexcept
    {
      m_mesh      = std::move(rhs.m_mesh);
      m_ownerId   = rhs.m_ownerId;
      m_isVisible = rhs.m_isVisible;
      m_alphaMode = rhs.m_alphaMode;
      return *this;
    }

  private:
    EntityId m_ownerId;
    asset::CMeshHandle m_mesh;
    bool m_isVisible       = true;
    EAlphaMode m_alphaMode = EAlphaMode::Opaque;
  };
}
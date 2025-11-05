export module Engine.Runtime.GameObject.RenderComp;
import Engine.Runtime.GameObject.BaseComp;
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


  export class CRenderComp : public CBaseComp
  {
  public:
    explicit CRenderComp(asset::CMeshHandle mesh)
      : m_mesh(std::move(mesh))
    {
    }

    CRenderComp(const CRenderComp&)            = delete;
    CRenderComp& operator=(const CRenderComp&) = delete;
    CRenderComp(CRenderComp&&)                 = default;

    CRenderComp& operator=(CRenderComp&& rhs) noexcept
    {
      m_mesh      = std::move(rhs.m_mesh);
      m_ownerId   = rhs.m_ownerId;
      m_isVisible = rhs.m_isVisible;
      m_alphaMode = rhs.m_alphaMode;
      return *this;
    }

  private:
    asset::CMeshHandle m_mesh;
    bool m_isVisible       = true;
    EAlphaMode m_alphaMode = EAlphaMode::Opaque;
  };
}
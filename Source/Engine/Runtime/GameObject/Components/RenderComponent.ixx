export module Engine.Runtime.GameObject.RenderComponent;
import Engine.Foundation.EntityExport;
import Engine.Runtime.Assets.MeshManager;
import Engine.Foundation.CoreTypes;
import Engine.Runtime.Systems.Render;
import <utility>;

namespace object
{
  export class CRenderComponent
  {
  public:
    explicit CRenderComponent(
        EntityId id,
        sys::CRenderSystem& renderSys,
        const asset::CMeshHandle& mesh,
        bool m_isVisible            = true,
        sys::EAlphaMode m_alphaMode = sys::EAlphaMode::Opaque)
      : m_ownerId{id},
        m_renderSystem{renderSys}
    {
      m_renderSystem.attachRenderData(m_ownerId, mesh, m_isVisible, m_alphaMode);
    }

    ~CRenderComponent()
    {
      m_renderSystem.detachRenderData(m_ownerId);
    }

    void changeAlphaMode(sys::EAlphaMode newMode)
    {
      m_renderSystem.changeAlphaMode(m_ownerId, newMode);
    }

    void changeVisibility(bool isVisible)
    {
      m_renderSystem.changeVisibility(m_ownerId, isVisible);
    }

  private:
    EntityId m_ownerId;
    sys::CRenderSystem& m_renderSystem;
  };
}
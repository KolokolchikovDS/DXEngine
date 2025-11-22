export module Engine.Runtime.GameObject.RenderComponent;
import Engine.Runtime.Assets.MeshManager;
import Engine.Foundation.CoreTypes;
import Engine.Runtime.Systems.Render;
import Engine.Foundation.IdExport;
import <utility>;


namespace object
{
  export class CRenderComponent
  {
  public:
    explicit CRenderComponent(
        core::CObjectId ownerId,
        sys::CRenderSystem& renderSys,
        core::CGpuMeshId meshId,
        bool m_isVisible            = true,
        sys::EAlphaMode m_alphaMode = sys::EAlphaMode::Opaque)
      : m_ownerId{ownerId},
        m_renderSystem{renderSys}
    {
      m_renderSystem.attachRenderData(m_ownerId, meshId, m_isVisible, m_alphaMode);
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
    core::CObjectId m_ownerId;
    sys::CRenderSystem& m_renderSystem;
  };
}
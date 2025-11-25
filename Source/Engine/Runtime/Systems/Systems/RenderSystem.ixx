export module Engine.Runtime.Systems.Render;
import Engine.Runtime.Assets.MeshManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;


namespace sys
{
  export class CRenderSystem
  {
  public:
    CRenderSystem() = default;

    void attachRenderData(
        core::CObjectId ownerId,
        const core::SMeshDrawingInfo& info,
        bool m_isVisible             = true,
        core::EAlphaMode m_alphaMode = core::EAlphaMode::Opaque)
    {
      core::SRenderData data{.drawingInfo = info, .isVisible = m_isVisible, .alphaMode = m_alphaMode};
      m_renderData.emplace(ownerId, data);
    }

    void detachRenderData(core::CObjectId ownerId)
    {
      m_renderData.erase(ownerId);
    }

    void changeAlphaMode(core::CObjectId ownerId, core::EAlphaMode newMode)
    {
      if (m_renderData.contains(ownerId))
        m_renderData.at(ownerId).alphaMode = newMode;
    }

    void changeVisibility(core::CObjectId ownerId, bool isVisible)
    {
      if (m_renderData.contains(ownerId))
        m_renderData.at(ownerId).isVisible = isVisible;
    }

  private:
    FHashFlatMap<core::CObjectId, core::SRenderData> m_renderData;
  };
}
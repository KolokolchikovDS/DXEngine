export module Engine.Runtime.Systems.Render;
import Engine.Runtime.Assets.MeshManager;
import Engine.Foundation.CoreTypes;
import Engine.Foundation.IdExport;


namespace sys
{
  export enum class EAlphaMode
  {
    Opaque,
    AlphaTested,
    Transparent
  };

  
  struct SRenderData
  {
    core::CGpuMeshId meshId;
    bool isVisible       = true;
    EAlphaMode alphaMode = EAlphaMode::Opaque;
  };

  
  export class CRenderSystem
  {
  public:
    CRenderSystem() = default;

    void attachRenderData(core::CObjectId ownerId, core::CGpuMeshId meshId,
        bool m_isVisible            = true,
        sys::EAlphaMode m_alphaMode = sys::EAlphaMode::Opaque)
    {
      SRenderData data {.meshId = meshId, .isVisible = m_isVisible, .alphaMode = m_alphaMode};
      m_renderData.emplace(ownerId, data);
    }

    void detachRenderData(core::CObjectId ownerId)
    {
      m_renderData.erase(ownerId);
    }

    void changeAlphaMode(core::CObjectId ownerId, EAlphaMode newMode)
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
    FHashFlatMap<core::CObjectId, SRenderData> m_renderData;
  };
}
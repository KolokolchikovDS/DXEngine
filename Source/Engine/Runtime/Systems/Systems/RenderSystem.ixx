export module Engine.Runtime.Systems.Render;
import Engine.Runtime.Assets.MeshManager;
import Engine.Foundation.CoreTypes;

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
    asset::CMeshHandle mesh;
    bool isVisible       = true;
    EAlphaMode alphaMode = EAlphaMode::Opaque;
  };

  
  export class CRenderSystem
  {
  public:
    CRenderSystem() = default;

    void attachRenderData(EntityId ownerId, const asset::CMeshHandle& mesh,
        bool m_isVisible            = true,
        sys::EAlphaMode m_alphaMode = sys::EAlphaMode::Opaque)
    {
      SRenderData data {.mesh = mesh, .isVisible = m_isVisible, .alphaMode = m_alphaMode};
      m_renderData.emplace(ownerId, data);
    }

    void detachRenderData(EntityId ownerId)
    {
      m_renderData.erase(ownerId);
    }

    void changeAlphaMode(EntityId ownerId, EAlphaMode newMode)
    {
      if (m_renderData.contains(ownerId))
        m_renderData.at(ownerId).alphaMode = newMode;
    }

    void changeVisibility(EntityId ownerId, bool isVisible)
    {
      if (m_renderData.contains(ownerId))
        m_renderData.at(ownerId).isVisible = isVisible;
    }

  private:
    FHashFlatMap<EntityId, SRenderData> m_renderData;
  };
}
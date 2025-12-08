export module Engine.Runtime.Systems.Render;

import Engine.Runtime.Assets.MeshManager;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;
import Engine.Foundation.InstanceId;

import <ranges>;

namespace sys
{
  export class CRenderSystem
  {
  public:
    CRenderSystem() = default;

    CRenderSystem(const CRenderSystem&) = delete;
    CRenderSystem& operator=(const CRenderSystem&) = delete;

    void attachRenderData(
        core::CObjectId ownerId,
        const core::SMeshDrawingInfo& item,
        core::CInstanceId instanceId,
        bool m_isVisible             = true,
        core::EAlphaMode m_alphaMode = core::EAlphaMode::Opaque);

    void detachRenderData(core::CObjectId ownerId);
    void changeAlphaMode(core::CObjectId ownerId, core::EAlphaMode newMode);
    void changeVisibility(core::CObjectId ownerId, bool isVisible);

    bool contains(core::CObjectId id) const noexcept;
    core::SMeshRenderData objectRenderData(core::CObjectId id) const noexcept;
    auto renderDataView() const noexcept { return m_renderData | std::views::values; }

  private:
    FHashFlatMap<core::CObjectId, core::SMeshRenderData> m_renderData;
  };
}
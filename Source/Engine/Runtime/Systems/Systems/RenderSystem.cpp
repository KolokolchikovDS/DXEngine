module Engine.Runtime.Systems.Render;
import <ranges>;


void sys::CRenderSystem::attachRenderData(
    core::CObjectId ownerId,
    const core::SMeshDrawingInfo& item,
    core::CInstanceId instanceId,
    bool m_isVisible,
    core::EAlphaMode m_alphaMode)
{
  core::SMeshRenderData data{.drawingInfo = item, .isInitialize = true, .isVisible = m_isVisible, .alphaMode = m_alphaMode,
                             .instanceId = instanceId};
  m_renderData.emplace(ownerId, data);
}

void sys::CRenderSystem::detachRenderData(core::CObjectId ownerId)
{
  m_renderData.erase(ownerId);
}

void sys::CRenderSystem::changeAlphaMode(core::CObjectId ownerId, core::EAlphaMode newMode)
{
  if (m_renderData.contains(ownerId))
    m_renderData.at(ownerId).alphaMode = newMode;
}

void sys::CRenderSystem::changeVisibility(core::CObjectId ownerId, bool isVisible)
{
  if (m_renderData.contains(ownerId))
    m_renderData.at(ownerId).isVisible = isVisible;
}

bool sys::CRenderSystem::contains(core::CObjectId id) const noexcept
{
  return m_renderData.contains(id);
}

core::SMeshRenderData sys::CRenderSystem::objectRenderData(core::CObjectId id) const noexcept
{
  if (const auto it = m_renderData.find(id); it != m_renderData.end())
    return it->second;
  return core::SMeshRenderData{};
}
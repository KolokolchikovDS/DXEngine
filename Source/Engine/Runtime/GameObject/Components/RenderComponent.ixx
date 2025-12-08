export module Engine.Runtime.GameObject.RenderComponent;

import Engine.Runtime.Assets.MeshManager;
import Engine.Runtime.Systems.Render;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;
import Engine.Foundation.InstanceId;

import <utility>;


namespace object
{
  export class CRenderComponent
  {
  public:
    explicit CRenderComponent(
        core::CObjectId ownerId,
        sys::CRenderSystem* renderSys,
        const core::SMeshDrawingInfo& item,
        core::CInstanceId instanceId,
        bool m_isVisible             = true,
        core::EAlphaMode m_alphaMode = core::EAlphaMode::Opaque)
      : m_ownerId{ownerId},
        m_renderSystem{renderSys}
    {
      m_renderSystem->attachRenderData(m_ownerId, item, instanceId, m_isVisible, m_alphaMode);
    }

    CRenderComponent(const CRenderComponent&)            = delete;
    CRenderComponent& operator=(const CRenderComponent&) = delete;

    CRenderComponent(CRenderComponent&& other) noexcept
      : m_ownerId(other.m_ownerId),
        m_renderSystem(other.m_renderSystem)
    {
      other.m_ownerId      = core::CObjectId::invalid();
      other.m_renderSystem = nullptr;
    }

    CRenderComponent& operator=(CRenderComponent&& other) noexcept
    {
      if (this != &other)
      {
        if (isValid())
          m_renderSystem->detachRenderData(m_ownerId);

        m_ownerId            = other.m_ownerId;
        m_renderSystem       = other.m_renderSystem;
        other.m_ownerId      = core::CObjectId::invalid();
        other.m_renderSystem = nullptr;
      }
      return *this;
    }

    ~CRenderComponent()
    {
      if (isValid())
        m_renderSystem->detachRenderData(m_ownerId);
    }

    void changeAlphaMode(core::EAlphaMode newMode)
    {
      m_renderSystem->changeAlphaMode(m_ownerId, newMode);
    }

    void changeVisibility(bool isVisible)
    {
      m_renderSystem->changeVisibility(m_ownerId, isVisible);
    }

  private:
    bool isValid() const { return m_ownerId != core::CObjectId::invalid() && m_renderSystem != nullptr; }


    core::CObjectId m_ownerId;
    sys::CRenderSystem* m_renderSystem;
  };
}
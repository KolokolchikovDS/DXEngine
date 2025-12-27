export module Engine.Runtime.Gameplay.Components.Render;

import Engine.Runtime.Assets.MeshManager;

import Engine.Runtime.Gameplay.Systems.Render;

import Engine.Foundation.CoreTypes;
import Engine.Foundation.RenderTypes;
import Engine.Foundation.IdExport;
import Engine.Foundation.InstanceId;

import <utility>;


namespace gameplay
{
  export class CRenderComponent
  {
  public:
    explicit CRenderComponent(
        gameplay::CRenderSystem* renderSys,
        const asset::CMeshAsset* pMeshAsset,
        core::CInstanceId instanceId)
      : m_assetId{pMeshAsset->id()},
        m_instanceId{instanceId},
        m_renderSystem{renderSys}
    {
      gameplay::SRenderComponentData data;
      data.instanceId = m_instanceId;
      data.pMeshAsset = pMeshAsset;

      m_renderSystem->attachRenderData(std::move(data));
    }

    CRenderComponent(const CRenderComponent&)            = delete;
    CRenderComponent& operator=(const CRenderComponent&) = delete;

    CRenderComponent(CRenderComponent&& rhs) noexcept
      : m_assetId{std::exchange(rhs.m_assetId, core::CAssetId::invalid())},
        m_instanceId{std::exchange(rhs.m_instanceId, core::CInstanceId::invalid())},
        m_renderSystem{std::exchange(rhs.m_renderSystem, nullptr)}
    {
    }

    CRenderComponent& operator=(CRenderComponent&& rhs) noexcept
    {
      if (this != &rhs)
      { // TODO: remove comments
        // if (isValid())
        //   m_renderSystem->detachRenderData(m_assetId, m_instanceId);

        m_assetId      = std::exchange(rhs.m_assetId, core::CAssetId::invalid());
        m_instanceId   = std::exchange(rhs.m_instanceId, core::CInstanceId::invalid());
        m_renderSystem = std::exchange(rhs.m_renderSystem, nullptr);
      }
      return *this;
    }

    ~CRenderComponent()
    {// TODO: remove comments
      // if (isValid())
      //   m_renderSystem->detachRenderData(m_assetId, m_instanceId);
    }

  
  private:
    bool isValid() const
    {
      return m_assetId != core::CAssetId::invalid() && m_instanceId != core::CInstanceId::invalid() && m_renderSystem != nullptr;
    }

    core::CAssetId m_assetId;
    core::CInstanceId m_instanceId;
    gameplay::CRenderSystem* m_renderSystem;
  };
}